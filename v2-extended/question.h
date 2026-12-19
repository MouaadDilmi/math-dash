// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// question.h - random math questions for the two-button format
#ifndef QUESTION_H
#define QUESTION_H

#include <stdio.h>
#include "pico/rand.h"

struct Question
{
    char header[20];     // "TRUE OR FALSE?" or "WHICH IS BIGGER?"
    char text[24];       // e.g. "7x8=54?" or "6x7 or 41"
    bool trueFalse;      // true: TRUE/FALSE question, false: which-is-bigger
    bool leftIsCorrect;  // the correct button
};

class QuestionGenerator
{
private:
    static unsigned randRange(unsigned lo, unsigned hi) { return lo + get_rand_32() % (hi - lo + 1); }

    // A wrong value close to the real answer, so the question needs real thought.
    static unsigned nearbyWrong(unsigned answer)
    {
        unsigned spread = answer / 10 < 2 ? 2 : answer / 10;
        unsigned offset = randRange(1, spread);
        if (randRange(0, 1) == 0 && answer > offset)
            return answer - offset;
        return answer + offset;
    }

public:
    // level 1..5: operands from 2..8 (level 1) up to 2..20 (level 5)
    static Question next(unsigned level)
    {
        unsigned maxN = 5 + 3 * level;
        bool multiply = randRange(0, 2) > 0; // 2 of 3 questions are multiplication
        unsigned a, b, answer;
        char op;
        if (multiply)
        {
            a = randRange(2, maxN);
            b = randRange(2, maxN);
            answer = a * b;
            op = 'x';
        }
        else
        {
            a = randRange(5, maxN * 4);
            b = randRange(5, maxN * 4);
            answer = a + b;
            op = '+';
        }
        unsigned wrong = nearbyWrong(answer);

        Question q;
        if (randRange(0, 1) == 0)
        {
            bool showTrue = randRange(0, 1) == 0;
            q.trueFalse = true;
            q.leftIsCorrect = showTrue; // LEFT = TRUE
            snprintf(q.header, sizeof q.header, "TRUE OR FALSE?");
            snprintf(q.text, sizeof q.text, "%u%c%u=%u?", a, op, b, showTrue ? answer : wrong);
        }
        else
        {
            bool exprFirst = randRange(0, 1) == 0;
            bool exprBigger = answer > wrong;
            q.trueFalse = false;
            q.leftIsCorrect = exprFirst ? exprBigger : !exprBigger; // LEFT = first value
            snprintf(q.header, sizeof q.header, "WHICH IS BIGGER?");
            if (exprFirst)
                snprintf(q.text, sizeof q.text, "%u%c%u or %u", a, op, b, wrong);
            else
                snprintf(q.text, sizeof q.text, "%u or %u%c%u", wrong, a, op, b);
        }
        return q;
    }
};

#endif
