// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// game_screen.cpp - 16x2 screen layouts
//
//   QUESTION            RESULT              TITLE
//   7x8=54?      T/F    RIGHT!  +18         MATH DASH   LV 3
//   #####___  86 vvv    1.24s  x2           L=LEVEL R=START
//   bar      score lives
#include "game_screen.h"
#include "pins.h"
#include <stdio.h>
#include <string.h>

// 5x8 custom glyphs: bar cells with 1..5 columns filled, and a heart
static const uint8_t BAR_GLYPHS[5][8] = {
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10},
    {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18},
    {0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C},
    {0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E},
    {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F},
};
static const uint8_t HEART_GLYPH[8] = {0x00, 0x0A, 0x1F, 0x1F, 0x0E, 0x04, 0x00, 0x00};

static constexpr int BAR_CELLS = 8; // 8 cells x 5 columns = 40 steps

bool GameScreen::begin()
{
    if (!lcd.init())
        return false;
    for (int i = 0; i < 5; i++)
        lcd.createChar(CH_BAR1 + i, BAR_GLYPHS[i]);
    lcd.createChar(CH_HEART, HEART_GLYPH);
    return true;
}

void GameScreen::drawTitle(unsigned level, unsigned best, bool showBest)
{
    char line[24];
    snprintf(line, sizeof line, "MATH DASH   LV %u", level);
    lcd.printLine(0, line);
    if (showBest)
        snprintf(line, sizeof line, "BEST SCORE %u", best);
    else
#if USE_KNOB
        snprintf(line, sizeof line, "KNOB=LV R=START");
#else
        snprintf(line, sizeof line, "L=LEVEL R=START");
#endif
    lcd.printLine(1, line);
}

void GameScreen::drawCountdown(int step)
{
    lcd.printLine(0, "   GET READY");
    if (step == 0)
        lcd.printLine(1, "      GO!");
    else
    {
        char line[24];
        snprintf(line, sizeof line, "       %d", step);
        lcd.printLine(1, line);
    }
}

void GameScreen::buildQuestionLine(char out[17], const Question &q)
{
    // Question on the left, answer hint on the right: "T/F" or "1/2"
    memset(out, ' ', 16);
    out[16] = 0;
    size_t n = strlen(q.text);
    if (n > 16) n = 16;
    memcpy(out, q.text, n);
    if (n <= 12)
        memcpy(out + 13, q.trueFalse ? "T/F" : "1/2", 3);
}

void GameScreen::drawQuestion(const Question &q)
{
    char line[17];
    buildQuestionLine(line, q);
    lcd.printLine(0, line);
}

void GameScreen::buildStatusLine(char out[17], unsigned percentLeft, unsigned score, unsigned lives)
{
    memset(out, ' ', 16);
    out[16] = 0;
    if (percentLeft > 100) percentLeft = 100;
    int steps = (int)(percentLeft * (BAR_CELLS * 5) + 99) / 100; // round up so the bar is never empty early
    for (int i = 0; i < BAR_CELLS; i++)
    {
        int fill = steps - i * 5;
        if (fill > 5) fill = 5;
        out[i] = (fill <= 0) ? ' ' : (char)(CH_BAR1 + fill - 1);
    }
    char num[8];
    snprintf(num, sizeof num, "%4u", score > 9999 ? 9999 : score);
    memcpy(out + 9, num, 4);
    for (unsigned i = 0; i < 3; i++)
        out[13 + i] = (i < lives) ? CH_HEART : ' ';
}

void GameScreen::drawStatus(unsigned percentLeft, unsigned score, unsigned lives)
{
    char line[17];
    buildStatusLine(line, percentLeft, score, lives);
    lcd.printLine(1, line);
}

void GameScreen::drawResult(Result r, unsigned points, unsigned multiplier, uint32_t reactionMs, const Question &q)
{
    char line[24];
    if (r == Result::CORRECT)
    {
        snprintf(line, sizeof line, "RIGHT!  +%u", points);
        lcd.printLine(0, line);
        if (multiplier > 1)
            snprintf(line, sizeof line, "%lu.%02lus  x%u STREAK", (unsigned long)(reactionMs / 1000),
                     (unsigned long)((reactionMs % 1000) / 10), multiplier);
        else
            snprintf(line, sizeof line, "%lu.%02lus", (unsigned long)(reactionMs / 1000),
                     (unsigned long)((reactionMs % 1000) / 10));
        lcd.printLine(1, line);
    }
    else
    {
        lcd.printLine(0, r == Result::TIMEOUT ? "TIME UP!" : "OOPS!");
        const char *answer = q.trueFalse ? (q.leftIsCorrect ? "TRUE" : "FALSE") : (q.leftIsCorrect ? "1st" : "2nd");
        snprintf(line, sizeof line, "ANSWER: %s", answer);
        lcd.printLine(1, line);
    }
}

void GameScreen::drawGameOver(unsigned score, unsigned best, bool newBest)
{
    char line[24];
    snprintf(line, sizeof line, "GAME OVER  %u", score);
    lcd.printLine(0, line);
    if (newBest)
        lcd.printLine(1, "NEW BEST SCORE!");
    else
    {
        snprintf(line, sizeof line, "BEST %u", best);
        lcd.printLine(1, line);
    }
}
