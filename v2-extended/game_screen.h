// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// game_screen.h - OUTPUT class: draws each Math Dash screen on the 16x2 LCD
#ifndef GAME_SCREEN_H
#define GAME_SCREEN_H

#include "lcd1602.h"
#include "question.h"

enum class Result { CORRECT, WRONG, TIMEOUT };

// Custom LCD characters (slot 0 is avoided because 0 ends a C string)
constexpr char CH_BAR1 = 1; // bar cells with 1..5 filled columns use slots 1..5
constexpr char CH_HEART = 6;

class GameScreen
{
private:
    Lcd1602 lcd;

public:
    bool begin();
    uint8_t lcdAddress() const { return lcd.address(); }

    void drawTitle(unsigned level, unsigned best, bool showBest);
    void drawCountdown(int step);                    // 3, 2, 1, then 0 = GO
    void drawQuestion(const Question &q);
    void drawStatus(unsigned percentLeft, unsigned score, unsigned lives); // line 2: timer bar, score, hearts
    void drawResult(Result r, unsigned points, unsigned multiplier, uint32_t reactionMs, const Question &q);
    void drawGameOver(unsigned score, unsigned best, bool newBest);

    // Pure text builders, kept separate so they can be tested on a PC
    static void buildStatusLine(char out[17], unsigned percentLeft, unsigned score, unsigned lives);
    static void buildQuestionLine(char out[17], const Question &q);
};

#endif
