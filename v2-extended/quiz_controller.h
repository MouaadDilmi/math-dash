// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// quiz_controller.h - CONTROLLER class: game state machine, scoring and USB serial
#ifndef QUIZ_CONTROLLER_H
#define QUIZ_CONTROLLER_H

#include "inputs.h"
#include "outputs.h"
#include "game_screen.h"
#include "question.h"
#include "timer.h"

enum class State { TITLE, COUNTDOWN, QUESTION, FEEDBACK, GAME_OVER };

class QuizController
{
public:
    // knob may be nullptr: the left button then picks the starting level
    QuizController(AnswerButtons &buttons, LevelKnob *knob, FeedbackPanel &panel, GameScreen &screen);
    void begin();
    void update(); // call every loop; never blocks

private:
    AnswerButtons &buttons;
    LevelKnob *knob;
    FeedbackPanel &panel;
    GameScreen &screen;

    // Game rules
    static constexpr unsigned MAX_LIVES = 3;
    static constexpr unsigned MAX_LEVEL = 5;
    static constexpr uint32_t COUNTDOWN_STEP_MS = 1000;
    static constexpr uint32_t GO_MS = 600;
    static constexpr uint32_t FEEDBACK_MS = 1200;
    static constexpr uint32_t STATUS_REDRAW_MS = 100;
    static constexpr uint32_t TICK_ZONE_MS = 2000;
    static constexpr uint32_t TICK_MS = 500;
    static constexpr uint32_t BLINK_MS = 300;
    static constexpr uint32_t GAME_OVER_LOCK_MS = 1000;
    static constexpr uint32_t TITLE_SWAP_MS = 2500;

    State state = State::TITLE;
    Question current{};
    unsigned startLevel = 1, level = 1;
    unsigned score = 0, best = 0, streak = 0, lives = MAX_LIVES;
    unsigned correctCount = 0, questionNumber = 0;
    uint32_t windowMs = 5000;
    int countdownStep = 3;
    bool blinkPhase = false;
    bool titleShowsBest = false;
    bool feedbackPressNoted = false;

    Timer questionTimer, countdownTimer, feedbackTimer, statusTimer, tickTimer, blinkTimer, gameOverTimer, titleTimer;

    // Session statistics (for the "stats" command)
    unsigned statQuestions = 0, statCorrect = 0;
    uint32_t statReactionSum = 0;

    // Serial command line buffer
    char cmd[32];
    unsigned cmdLen = 0;

    void setState(State next);
    void enterTitle();
    void enterCountdown();
    void nextQuestion();
    void finishQuestion(Result r, Choice c, uint32_t reactionMs);
    void enterGameOver();

    void updateTitle(Choice c);
    void updateCountdown();
    void updateQuestion(Choice c);
    void updateFeedback(Choice c);
    void updateGameOver(Choice c);

    void pollSerial();
    void handleCommand(char *line);
    void printStats() const;
    void printHelp() const;

    unsigned multiplier() const { return streak >= 5 ? 3 : (streak >= 3 ? 2 : 1); }
    static uint32_t windowForLevel(unsigned lv) { return 5000 - (lv - 1) * 500; }
    static const char *stateName(State s);
};

#endif
