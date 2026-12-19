// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// pins.h - GPIO assignments for Math Dash
#ifndef PINS_H
#define PINS_H

// Answer buttons (to GND, internal pull-ups)
constexpr unsigned PIN_BTN_TRUE  = 2;   // left button: TRUE / 1st value / change level
constexpr unsigned PIN_BTN_FALSE = 3;   // right button: FALSE / 2nd value / start

// 1602 LCD with I2C backpack (PCF8574) on I2C0. Powered from VBUS (5 V).
constexpr unsigned PIN_LCD_SDA = 4;
constexpr unsigned PIN_LCD_SCL = 5;

// Feedback LEDs (10 mm), each through a 220 ohm resistor to GND
constexpr unsigned PIN_LED_RED    = 6;
constexpr unsigned PIN_LED_YELLOW = 10; // PWM: time remaining
constexpr unsigned PIN_LED_GREEN  = 15;

// Buzzer: + to GP22, - to GND
constexpr unsigned PIN_BUZZER = 22;

// Optional level knob: potentiometer wiper on ADC0 (only used when USE_KNOB = 1)
constexpr unsigned PIN_POT       = 26;
constexpr unsigned POT_ADC_INPUT = 0;

// Build options (also settable from CMakeLists.txt)
//   BUZZER_ACTIVE = 1: active buzzer (OSEPP 3-24 V), switched on/off
//   BUZZER_ACTIVE = 0: passive buzzer or Wokwi, driven with PWM tones
#ifndef BUZZER_ACTIVE
#define BUZZER_ACTIVE 1
#endif
//   USE_KNOB = 1: potentiometer picks the starting level; 0: the left button does
#ifndef USE_KNOB
#define USE_KNOB 0
#endif

#endif
