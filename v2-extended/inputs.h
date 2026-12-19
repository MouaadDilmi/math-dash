// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// inputs.h - INPUT classes: debounced button, the two answer buttons, the level knob
#ifndef INPUTS_H
#define INPUTS_H

#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "timer.h"

// One push button wired between a GPIO and GND (internal pull-up).
class Button
{
private:
    unsigned pin;
    bool rawPressed = false;
    bool stablePressed = false;
    bool pressedEvent = false;
    Timer changeTimer;
    static constexpr uint32_t DEBOUNCE_MS = 20;

public:
    explicit Button(unsigned p) : pin(p)
    {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }

    // Call once per loop.
    void update()
    {
        pressedEvent = false;
        bool raw = (gpio_get(pin) == 0); // pressed = LOW
        if (raw != rawPressed)
        {
            rawPressed = raw;
            changeTimer.start();
        }
        if (changeTimer.expired(DEBOUNCE_MS) && raw != stablePressed)
        {
            stablePressed = raw;
            if (stablePressed)
                pressedEvent = true;
        }
    }

    bool justPressed() const { return pressedEvent; } // true for one update after a press
    bool isDown() const { return stablePressed; }
};

enum class Choice { NONE, LEFT, RIGHT, BOTH };

// The TRUE (left) and FALSE (right) answer buttons.
class AnswerButtons
{
private:
    Button left;
    Button right;

public:
    AnswerButtons(unsigned leftPin, unsigned rightPin) : left(leftPin), right(rightPin) {}

    void update()
    {
        left.update();
        right.update();
    }

    // LEFT / RIGHT = one new press. BOTH = a new press while the other button is held.
    Choice read() const
    {
        bool l = left.justPressed();
        bool r = right.justPressed();
        if ((l && (r || right.isDown())) || (r && left.isDown()))
            return Choice::BOTH;
        if (l)
            return Choice::LEFT;
        if (r)
            return Choice::RIGHT;
        return Choice::NONE;
    }
};

// Potentiometer that selects the starting level 1..5.
// A new level is accepted only after 3 identical samples (300 ms) to stop flicker at a boundary.
class LevelKnob
{
private:
    unsigned adcInput;
    Timer sampleTimer;
    unsigned level = 1;
    unsigned candidate = 1;
    unsigned sameCount = 0;
    bool changed = false;
    static constexpr uint32_t SAMPLE_MS = 100;

    static unsigned rawToLevel(uint16_t raw) { return 1 + (raw * 5u) / 4096u; }

public:
    LevelKnob(unsigned pin, unsigned input) : adcInput(input)
    {
        adc_init();
        adc_gpio_init(pin);
        adc_select_input(adcInput);
        level = candidate = rawToLevel(adc_read());
    }

    // Call once per loop. Returns true when the level changed.
    bool update()
    {
        changed = false;
        if (!sampleTimer.expired(SAMPLE_MS))
            return false;
        sampleTimer.start();
        adc_select_input(adcInput);
        unsigned reading = rawToLevel(adc_read());
        if (reading == candidate)
            sameCount++;
        else
        {
            candidate = reading;
            sameCount = 1;
        }
        if (sameCount >= 3 && candidate != level)
        {
            level = candidate;
            changed = true;
        }
        return changed;
    }

    unsigned getLevel() const { return level; }
};

#endif
