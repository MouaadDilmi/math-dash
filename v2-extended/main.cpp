// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// main.cpp - Math Dash: a handheld math trainer for kids
// CET 2411 final project | Raspberry Pi Pico 2 W | C++ / Pico SDK
#include <stdio.h>
#include "pico/stdlib.h"
#include "pins.h"
#include "inputs.h"
#include "outputs.h"
#include "game_screen.h"
#include "quiz_controller.h"

int main()
{
    stdio_init_all();

    AnswerButtons buttons(PIN_BTN_TRUE, PIN_BTN_FALSE);
    FeedbackPanel panel(PIN_LED_RED, PIN_LED_YELLOW, PIN_LED_GREEN, PIN_BUZZER);

    GameScreen screen;
    if (!screen.begin())
    {
        // No LCD answered on I2C: blink the red LED so the fault is visible without a computer
        printf("# ERROR: LCD not found at 0x27 or 0x3F. Check SDA=GP4, SCL=GP5, VCC=VBUS, GND.\n");
        Led red(PIN_LED_RED);
        Timer blink;
        bool on = false;
        while (true)
        {
            if (blink.expired(250))
            {
                blink.start();
                on = !on;
                red.set(on);
            }
        }
    }
    printf("# LCD found at 0x%02X\n", screen.lcdAddress());

#if USE_KNOB
    static LevelKnob knob(PIN_POT, POT_ADC_INPUT);
    LevelKnob *knobPtr = &knob;
#else
    LevelKnob *knobPtr = nullptr;
#endif

    QuizController game(buttons, knobPtr, panel, screen);
    game.begin();

    while (true)
        game.update(); // no blocking delays: every object keeps its own timers
}
