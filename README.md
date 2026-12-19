# Math Dash

A math trainer for kids on the Raspberry Pi Pico 2 W, written in C++ with the native Pico SDK.
The LCD shows a multiplication statement such as `7x8=54?`. The player presses TRUE or FALSE before time runs out. LEDs and a buzzer show whether the answer was right, and every answer is printed to the serial monitor.

CET 2411 final project, Fall 2026 - Mouaadh Dilmi.

## Two versions

| Folder | What it is |
| --- | --- |
| top-level files (v1-core) | **The version I present.** One `math_dash.cpp` in the same style as the Week 12-13 labs, with `LED.h`, `button.h` and `timer.h`. It meets every project requirement. |
| [`v2-extended/`](v2-extended) | An extended version with extra features, developed with help from an AI assistant (see below). Same hardware and pins. |

### What v1-core does

- A START button begins a game (and starts a new one after game over)
- Random multiplication statements (numbers 2-9); half are true and half are off by 1 to 5
- 5 seconds to answer; the yellow LED dims and the LCD counts down the seconds
- Right: green LED, short beep, +10 points. Wrong or time up: red LED, long beep, one life lost, and the LCD shows the right answer
- 3 lives, then game over with the score and best score
- States: `TITLE`, `QUESTION`, `FEEDBACK`, `GAME_OVER`
- One serial line per answer: question, player answer, result, reaction time, score, lives

### What v2-extended adds

Speed bonus points, streak multipliers, automatic levels, two question types (true/false and which-is-bigger), a timer bar and hearts drawn with custom LCD characters, a 3-2-1 countdown on the LEDs, warning ticks, serial commands (`start`, `level N`, `stats`), a CSV log, button debouncing and an LCD error check at startup.

## Hardware (both versions)

| Part | Pico 2 W pin |
| --- | --- |
| Inland 1602 I2C LCD: SDA / SCL | GP4 / GP5 |
| LCD VCC / GND | VBUS (5 V) / GND |
| TRUE button (left) | GP2 to GND |
| FALSE button (right) | GP3 to GND |
| START button (v1 only) | GP7 to GND |
| Red 10 mm LED + 220 Ohm | GP6 |
| Yellow 10 mm LED + 220 Ohm | GP10 (PWM) |
| Green 10 mm LED + 220 Ohm | GP15 |
| OSEPP active piezo buzzer (+ / -) | GP22 / GND |

Parts were bought at Micro Center: Inland 1602 I2C module, tactile button assortment, male-to-female jumper wires, OSEPP piezo buzzer 5-pack, 10 mm LEDs.

![Math Dash prototype](images/prototype.jpg)

Wokwi wiring diagram:

![Wokwi wiring](images/wokwi_wiring.png)

## Build (v1-core)

1. In VS Code, create a new Pico project named `math_dash` (Board: pico2_w, Language: C++, Console: USB).
2. Copy `math_dash.cpp`, `LED.h`, `button.h`, `timer.h`, `diagram.json` and `wokwi.toml` into the project folder.
3. Edit `target_link_libraries` in `CMakeLists.txt` as in this repo's `CMakeLists.txt` (add `pico_rand`, `hardware_i2c`, `hardware_pwm`).
4. Build. Flash `build/math_dash.uf2` by holding BOOTSEL and copying it to the RP2350 drive, or run it in Wokwi.

If the LCD lights up but shows no text, turn the contrast screw on the back of the LCD.

## AI assistance

I used Claude (Anthropic's AI assistant) during this project. It helped me choose parts, plan the design, and write and explain code. `v1-core` is the version I designed around the course labs and can explain line by line. `v2-extended` contains features that Claude helped me add; each of its source files starts with a note that says so.
