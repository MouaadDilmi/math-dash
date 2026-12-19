// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// outputs.h - OUTPUT classes: LED, PWM-dimmable LED, buzzer, and the feedback panel
#ifndef OUTPUTS_H
#define OUTPUTS_H

#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "timer.h"
#include "pins.h"

class Led
{
private:
    unsigned pin;

public:
    explicit Led(unsigned p) : pin(p)
    {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
        gpio_put(pin, 0);
    }
    void set(bool on) { gpio_put(pin, on); }
};

// LED with brightness 0..100 % using PWM at about 1 kHz.
class DimmableLed
{
private:
    unsigned slice, channel;
    static constexpr uint16_t WRAP = 999;

public:
    explicit DimmableLed(unsigned pin)
    {
        gpio_set_function(pin, GPIO_FUNC_PWM);
        slice = pwm_gpio_to_slice_num(pin);
        channel = pwm_gpio_to_channel(pin);
        pwm_set_clkdiv(slice, clock_get_hz(clk_sys) / 1000000.0f); // 1 MHz counter
        pwm_set_wrap(slice, WRAP);
        pwm_set_chan_level(slice, channel, 0);
        pwm_set_enabled(slice, true);
    }
    void setBrightness(unsigned percent)
    {
        if (percent > 100)
            percent = 100;
        pwm_set_chan_level(slice, channel, (WRAP + 1) * percent / 100);
    }
};

// Buzzer that stops by itself after the given time (no blocking).
// BUZZER_ACTIVE = 1: active buzzer, the pin is simply switched on and off (it makes its own tone).
// BUZZER_ACTIVE = 0: passive buzzer, the pin outputs a PWM square wave at the requested frequency.
class Buzzer
{
private:
    unsigned pin;
    unsigned slice = 0, channel = 0;
    Timer toneTimer;
    uint32_t durationMs = 0;
    bool playing = false;

public:
    explicit Buzzer(unsigned p) : pin(p)
    {
#if BUZZER_ACTIVE
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
        gpio_set_drive_strength(pin, GPIO_DRIVE_STRENGTH_12MA);
        gpio_put(pin, 0);
#else
        gpio_set_function(pin, GPIO_FUNC_PWM);
        slice = pwm_gpio_to_slice_num(pin);
        channel = pwm_gpio_to_channel(pin);
        pwm_set_clkdiv(slice, clock_get_hz(clk_sys) / 1000000.0f); // 1 MHz counter
        pwm_set_chan_level(slice, channel, 0);
        pwm_set_enabled(slice, true);
#endif
    }

    void beep(unsigned frequencyHz, uint32_t ms)
    {
#if BUZZER_ACTIVE
        (void)frequencyHz; // an active buzzer has a fixed pitch; length carries the meaning
        gpio_put(pin, 1);
#else
        uint32_t wrap = 1000000 / frequencyHz - 1;
        pwm_set_wrap(slice, wrap);
        pwm_set_chan_level(slice, channel, wrap / 2); // 50 % duty
#endif
        durationMs = ms;
        toneTimer.start();
        playing = true;
    }

    void update()
    {
        if (playing && toneTimer.expired(durationMs))
            stop();
    }

    void stop()
    {
#if BUZZER_ACTIVE
        gpio_put(pin, 0);
#else
        pwm_set_chan_level(slice, channel, 0);
#endif
        playing = false;
    }
};

// Groups the three LEDs and the buzzer.
class FeedbackPanel
{
private:
    Led red;
    DimmableLed yellow;
    Led green;
    Buzzer buzzer;

public:
    FeedbackPanel(unsigned redPin, unsigned yellowPin, unsigned greenPin, unsigned buzzerPin)
        : red(redPin), yellow(yellowPin), green(greenPin), buzzer(buzzerPin)
    {
        allOff();
    }

    void update() { buzzer.update(); }

    void allOff()
    {
        red.set(false);
        green.set(false);
        yellow.setBrightness(0);
        buzzer.stop();
    }

    void questionStarted()
    {
        red.set(false);
        green.set(false);
        yellow.setBrightness(100);
    }

    void setTimeLeft(unsigned percent) { yellow.setBrightness(percent); }

    void showCorrect()
    {
        yellow.setBrightness(0);
        red.set(false);
        green.set(true);
        buzzer.beep(1568, 150);
    }

    void showWrong()
    {
        yellow.setBrightness(0);
        green.set(false);
        red.set(true);
        buzzer.beep(196, 400);
    }

    void tick() { buzzer.beep(1000, 30); }

    // Race-start lights: step 3 = red, 2 = yellow, 1 = green, 0 = GO
    void countdownStep(int step)
    {
        red.set(step == 3);
        yellow.setBrightness(step == 2 ? 100 : 0);
        green.set(step == 1);
        buzzer.beep(step == 0 ? 1760 : 880, step == 0 ? 300 : 120);
    }

    void gameOverBlink(bool phase)
    {
        red.set(phase);
        green.set(!phase);
    }

    void playGameOver() { buzzer.beep(131, 800); }
    void playNewBest() { buzzer.beep(2093, 600); }
};

#endif
