// math_dash.cpp - Math Dash v1 (core version)
// CET 2411 Final Project - Mouaadh Dilmi - Fall 2026
//
// A math trainer for kids. The LCD shows a multiplication statement like "7x8=54?".
// The player presses START, then answers TRUE or FALSE before 5 seconds run out.
//   Right answer: green LED + short beep + 10 points
//   Wrong answer or time up: red LED + long beep + lose one life
// The yellow LED dims as time runs out. After 3 lives the game is over.
// Every answer is printed to the serial monitor over USB.
//
// Classes:
//   Input:      BUTTON (button.h)
//   Output:     LED, DIMMABLE_LED (LED.h), BUZZER, LCD (this file)
//   Controller: QuizGame (this file)
//   Timing:     TIMER (timer.h), never sleep_ms() inside the game logic
//
// Wiring:
//   TRUE button  GP2 -> GND        FALSE button GP3 -> GND
//   START button GP7 -> GND
//   LCD SDA      GP4               LCD SCL      GP5
//   LCD VCC      VBUS (5 V)        LCD GND      GND
//   Red LED      GP6  (220 ohm)    Yellow LED   GP10 (220 ohm)
//   Green LED    GP15 (220 ohm)    Buzzer (+)   GP22, (-) GND

#include <iostream>
#include <string>
#include "pico/stdlib.h"
#include "pico/rand.h"
#include "hardware/i2c.h"
#include "LED.h"
#include "button.h"
#include "timer.h"

using namespace std;

// ---------- Pin assignments ----------
const unsigned int TRUE_BUTTON_PIN = 2;
const unsigned int FALSE_BUTTON_PIN = 3;
const unsigned int START_BUTTON_PIN = 7;
const unsigned int LCD_SDA_PIN = 4;
const unsigned int LCD_SCL_PIN = 5;
const unsigned int RED_LED_PIN = 6;
const unsigned int YELLOW_LED_PIN = 10;
const unsigned int GREEN_LED_PIN = 15;
const unsigned int BUZZER_PIN = 22;

// ---------- Game settings ----------
const unsigned int ANSWER_TIME_MS = 5000;   // time to answer each question
const unsigned int FEEDBACK_TIME_MS = 1500; // how long the result stays on screen
const unsigned int START_LIVES = 3;
const unsigned int POINTS_PER_ANSWER = 10;

// ======================================================================
// OUTPUT CLASS: LCD - 16x2 character LCD with an I2C backpack (PCF8574)
// The backpack turns 2 I2C wires into the LCD's control pins.
// Each byte is sent as two 4-bit halves ("nibbles").
// ======================================================================
class LCD
{
private:
    unsigned char address = 0x27; // most backpacks use 0x27, some 0x3F

    // Send 4 bits plus control flags, then pulse the Enable pin so the LCD reads them
    void sendNibble(unsigned char data)
    {
        unsigned char value = data | 0x08; // 0x08 keeps the backlight on
        unsigned char bytes[3] = {value, (unsigned char)(value | 0x04), value}; // 0x04 = Enable
        i2c_write_blocking(i2c0, address, bytes, 3, false);
        sleep_us(50); // the LCD needs about 40 us per command
    }

    // isText = true for a character, false for a command
    void sendByte(unsigned char data, bool isText)
    {
        unsigned char mode = isText ? 0x01 : 0x00; // 0x01 = RS pin (text mode)
        sendNibble((data & 0xF0) | mode);          // high 4 bits
        sendNibble(((data << 4) & 0xF0) | mode);   // low 4 bits
    }

public:
    LCD(unsigned int sdaPin, unsigned int sclPin)
    {
        i2c_init(i2c0, 100000); // 100 kHz
        gpio_set_function(sdaPin, GPIO_FUNC_I2C);
        gpio_set_function(sclPin, GPIO_FUNC_I2C);
        gpio_pull_up(sdaPin);
        gpio_pull_up(sclPin);
    }

    // Start-up sequence from the LCD datasheet (runs once)
    void begin()
    {
        unsigned char test = 0;
        if (i2c_write_blocking(i2c0, 0x27, &test, 1, false) < 0)
            address = 0x3F; // no answer at 0x27, use the other common address

        sleep_ms(50);
        sendNibble(0x30);
        sleep_ms(5);
        sendNibble(0x30);
        sleep_us(150);
        sendNibble(0x30);
        sendNibble(0x20);      // switch to 4-bit mode
        sendByte(0x28, false); // 2 lines, 5x8 characters
        sendByte(0x0C, false); // display on, no cursor
        sendByte(0x01, false); // clear
        sleep_ms(2);
        sendByte(0x06, false); // cursor moves right after each character
    }

    // Write one full line (row 0 = top, row 1 = bottom), padded to 16 characters
    void printLine(int row, string text)
    {
        text.resize(16, ' ');
        sendByte(row == 0 ? 0x80 : 0xC0, false); // move to the start of the row
        for (char c : text)
            sendByte(c, true);
    }
};

// ======================================================================
// OUTPUT CLASS: BUZZER - active buzzer, switched on for a set time
// ======================================================================
class BUZZER
{
private:
    unsigned int pin;
    TIMER beepTimer;
    unsigned int beepLength = 0;
    bool on = false;

public:
    BUZZER(unsigned int p) : pin(p)
    {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
        gpio_put(pin, 0);
    }

    void beep(unsigned int ms)
    {
        gpio_put(pin, 1);
        on = true;
        beepLength = ms;
        beepTimer.start();
    }

    // Call every loop: turns the buzzer off when the time is up (no sleep)
    void update()
    {
        if (on && beepTimer.expired(beepLength))
        {
            gpio_put(pin, 0);
            on = false;
        }
    }
};

// ======================================================================
// CONTROLLER CLASS: QuizGame - game states, questions and scoring
// ======================================================================
enum GameState { TITLE, QUESTION, FEEDBACK, GAME_OVER };

class QuizGame
{
private:
    // Hardware the game uses
    BUTTON &trueButton;
    BUTTON &falseButton;
    BUTTON &startButton;
    LED &red;
    DIMMABLE_LED &yellow;
    LED &green;
    BUZZER &buzzer;
    LCD &lcd;

    // Game data
    GameState state = TITLE;
    TIMER answerTimer;
    TIMER feedbackTimer;
    unsigned int a = 0, b = 0, shown = 0; // the question is "a x b = shown?"
    bool statementIsTrue = false;
    unsigned int score = 0;
    unsigned int bestScore = 0;
    unsigned int lives = START_LIVES;
    unsigned int questionNumber = 0;
    unsigned int lastSecondsShown = 0;

    // Make a random question; half of them are true, half are off by 1 to 5
    void newQuestion()
    {
        a = 2 + get_rand_32() % 8; // 2..9
        b = 2 + get_rand_32() % 8;
        unsigned int answer = a * b;
        statementIsTrue = (get_rand_32() % 2 == 0);
        if (statementIsTrue)
            shown = answer;
        else
        {
            unsigned int offset = 1 + get_rand_32() % 5;
            if (get_rand_32() % 2 == 0 && answer > offset)
                shown = answer - offset; // a little too small
            else
                shown = answer + offset; // a little too big
        }
        questionNumber++;

        lcd.printLine(0, to_string(a) + "x" + to_string(b) + "=" + to_string(shown) + "?   T/F");
        red.setState(false);
        green.setState(false);
        yellow.setBrightness(100);
        lastSecondsShown = 0;
        answerTimer.start();
        state = QUESTION;
    }

    void checkAnswer(bool playerSaidTrue, unsigned int timeMs, bool timedOut)
    {
        bool correct = !timedOut && (playerSaidTrue == statementIsTrue);
        yellow.setBrightness(0);

        if (correct)
        {
            score += POINTS_PER_ANSWER;
            green.setState(true);
            buzzer.beep(150); // short beep
            lcd.printLine(0, "RIGHT! +10");
        }
        else
        {
            lives--;
            red.setState(true);
            buzzer.beep(600); // long beep
            lcd.printLine(0, timedOut ? "TIME UP!" : "OOPS!");
        }
        lcd.printLine(1, string("ANSWER: ") + (statementIsTrue ? "TRUE" : "FALSE"));

        // Communication: one line per answer to the serial monitor
        cout << "Q" << questionNumber << ": " << a << "x" << b << "=" << shown << "?"
             << "  player=" << (timedOut ? "NONE" : (playerSaidTrue ? "TRUE" : "FALSE"))
             << "  result=" << (correct ? "RIGHT" : (timedOut ? "TIMEOUT" : "WRONG"))
             << "  time=" << timeMs << "ms"
             << "  score=" << score << "  lives=" << lives << endl;

        feedbackTimer.start();
        state = FEEDBACK;
    }

    // Reset the score and lives, then ask the first question
    void startGame()
    {
        score = 0;
        lives = START_LIVES;
        questionNumber = 0;
        cout << "State: QUESTION (new game)" << endl;
        newQuestion();
    }

    void gameOver()
    {
        if (score > bestScore)
            bestScore = score;
        lcd.printLine(0, "GAME OVER");
        lcd.printLine(1, "SCORE " + to_string(score) + " BEST " + to_string(bestScore));
        red.setState(true);
        green.setState(false);
        buzzer.beep(1000);
        cout << "State: GAME_OVER  score=" << score << "  best=" << bestScore << endl;
        state = GAME_OVER;
    }

public:
    QuizGame(BUTTON &t, BUTTON &f, BUTTON &s, LED &r, DIMMABLE_LED &y, LED &g, BUZZER &bz, LCD &l)
        : trueButton(t), falseButton(f), startButton(s), red(r), yellow(y), green(g), buzzer(bz), lcd(l) {}

    void showTitle()
    {
        red.setState(false);
        green.setState(false);
        yellow.setBrightness(0);
        lcd.printLine(0, "   MATH DASH");
        lcd.printLine(1, "  PRESS START");
        cout << "State: TITLE" << endl;
        state = TITLE;
    }

    // Call every loop
    void update()
    {
        trueButton.update();
        falseButton.update();
        startButton.update();
        buzzer.update();
        bool truePressed = trueButton.justPressed();
        bool falsePressed = falseButton.justPressed();
        bool startPressed = startButton.justPressed();

        switch (state)
        {
        case TITLE:
            if (startPressed)
                startGame();
            break;

        case QUESTION:
        {
            unsigned int elapsed = answerTimer.elapsed();
            if (truePressed)
                checkAnswer(true, elapsed, false);
            else if (falsePressed)
                checkAnswer(false, elapsed, false);
            else if (answerTimer.expired(ANSWER_TIME_MS))
                checkAnswer(false, ANSWER_TIME_MS, true);
            else
            {
                // Still waiting: dim the yellow LED and show the seconds left
                unsigned int left = ANSWER_TIME_MS - elapsed;
                yellow.setBrightness(left * 100 / ANSWER_TIME_MS);
                unsigned int secondsLeft = (left + 999) / 1000;
                if (secondsLeft != lastSecondsShown) // redraw only when the number changes
                {
                    lastSecondsShown = secondsLeft;
                    lcd.printLine(1, to_string(secondsLeft) + "s  SCORE " + to_string(score) +
                                         " L" + to_string(lives));
                }
            }
            break;
        }

        case FEEDBACK:
            // Button presses are ignored here
            if (feedbackTimer.expired(FEEDBACK_TIME_MS))
            {
                if (lives == 0)
                    gameOver();
                else
                    newQuestion();
            }
            break;

        case GAME_OVER:
            if (startPressed) // play again
                startGame();
            break;
        }
    }
};

// ======================================================================
int main()
{
    stdio_init_all();
    sleep_ms(2000); // time to open the serial monitor

    // Create the hardware objects
    BUTTON trueButton(TRUE_BUTTON_PIN);
    BUTTON falseButton(FALSE_BUTTON_PIN);
    BUTTON startButton(START_BUTTON_PIN);
    LED red(RED_LED_PIN);
    DIMMABLE_LED yellow(YELLOW_LED_PIN);
    LED green(GREEN_LED_PIN);
    BUZZER buzzer(BUZZER_PIN);
    LCD lcd(LCD_SDA_PIN, LCD_SCL_PIN);
    lcd.begin();

    // Create the game and show the title screen
    QuizGame game(trueButton, falseButton, startButton, red, yellow, green, buzzer, lcd);
    cout << "Math Dash v1 ready" << endl;
    game.showTitle();

    while (true)
    {
        game.update();
        sleep_ms(1);
    }
}
