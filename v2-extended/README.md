# Math Dash

A handheld math trainer for kids, built on a Raspberry Pi Pico 2 W in C++ with the native Pico SDK. The Pico shows a random addition or multiplication question on a 16x2 LCD. The child answers with two buttons before the timer bar runs out. Three 10 mm LEDs and a buzzer give feedback after every answer, and every answer is logged over USB serial as one CSV line.

CET 2411 final project, Fall 2026.

## How to play

1. Title screen: the left button changes the starting level (1-5), the right button starts.
2. The LEDs count down 3-2-1 (red, yellow, green), then GO.
3. Answer each question before the bar on line 2 empties:
   - `7x8=54?   T/F`: left = TRUE, right = FALSE
   - `6x7 or 41  1/2`: left = first value is bigger, right = second value is bigger
4. Green LED + short beep = right. Red LED + long beep = wrong or time up, and the LCD shows the answer.
5. Three mistakes end the game. The best score is kept until power-off.

Scoring: 10 points for an instant answer, falling to 2 at the deadline; x2 after 3 right in a row, x3 after 5. One level up every 3 correct answers: bigger numbers and a shorter window (5.0 s at level 1, 3.0 s at level 5).

## Parts

| Part | Notes |
| --- | --- |
| Raspberry Pi Pico 2 W | with headers |
| Inland 1602 I2C LCD module | HD44780 + PCF8574 backpack, address 0x27 (0x3F also detected) |
| 2 tactile push buttons | 12 mm |
| 3 LEDs, 10 mm (red, yellow, green) + 3 x 220 Ohm | |
| OSEPP piezo buzzer 23x10 mm, 3-24 V | active buzzer |
| Male-to-female jumper wires, breadboard | |

## Wiring

| Part | Pico 2 W pin |
| --- | --- |
| LCD GND | GND |
| LCD VCC | VBUS (5 V, pin 40) |
| LCD SDA | GP4 |
| LCD SCL | GP5 |
| TRUE button (left) | GP2 and GND |
| FALSE button (right) | GP3 and GND |
| Red LED (+ 220 Ohm to GND) | GP6 |
| Yellow LED (+ 220 Ohm to GND) | GP10 (PWM) |
| Green LED (+ 220 Ohm to GND) | GP15 |
| Buzzer red wire / black wire | GP22 / GND |
| Optional potentiometer wiper (`USE_KNOB=1`) | GP26, outer legs to 3V3 and GND |

LED long leg (anode) goes to the GPIO pin, short leg through the resistor to GND. Buttons use the internal pull-ups. If the LCD lights up but shows no text, turn the blue contrast screw on its back.

## Software structure

| File | Class | Role |
| --- | --- | --- |
| `inputs.h` | `Button`, `AnswerButtons`, `LevelKnob` | Input: debounced buttons, LEFT/RIGHT/BOTH, optional ADC knob |
| `outputs.h` | `Led`, `DimmableLed`, `Buzzer`, `FeedbackPanel` | Output: LEDs, PWM brightness, buzzer |
| `lcd1602.h/.cpp` | `Lcd1602` | Output: I2C driver for the HD44780 LCD through the PCF8574 backpack |
| `game_screen.h/.cpp` | `GameScreen` | Output: title, countdown, question, result and game-over screens; custom characters for the timer bar and hearts |
| `question.h` | `QuestionGenerator` | Random questions with `get_rand_32()` |
| `quiz_controller.h/.cpp` | `QuizController` | Controller: state machine, scoring, levels, serial log and commands |
| `timer.h` | `Timer` | Non-blocking millisecond timer |

States: `TITLE` -> `COUNTDOWN` -> `QUESTION` <-> `FEEDBACK` -> `GAME_OVER` -> `TITLE`.
The game loop never calls `sleep_ms`; every timed action uses a `Timer`. The only blocking delays are in the LCD power-up sequence.

## Serial interface

Lines starting with `#` are status messages. All other lines are CSV:

```
q,level,question,answer,result,reaction_ms,score,t_ms
7,2,7x8=54?,FALSE,OK,1840,86,51234
```

Commands (type in the serial monitor and press Enter): `start`, `level N` (1-5), `stats`, `help`.

## Build options (`CMakeLists.txt`)

- `BUZZER_ACTIVE=1` for the OSEPP active buzzer (switched on/off). Use `0` for a passive buzzer or for sound in Wokwi.
- `USE_KNOB=1` if a potentiometer is wired to GP26; the left button is then a normal answer button on the title screen.

## Build and flash

1. Open the folder in VS Code with the Raspberry Pi Pico extension (or set `PICO_SDK_PATH`).
2. `mkdir build && cd build && cmake .. && make`
3. Hold BOOTSEL, plug in the Pico 2 W, and copy `build/math_dash.uf2` to the RP2350 drive.

If the LCD is not found, the red LED blinks fast and the serial monitor prints an error.

## Run in Wokwi

Install the Wokwi extension in VS Code, build once, then run "Wokwi: Start Simulator". `wokwi.toml` points to the built firmware and `diagram.json` holds the circuit (LCD1602 in I2C mode). The serial monitor is wired to UART0 (GP0/GP1). Build with `BUZZER_ACTIVE=0` to hear the buzzer in the simulation.
