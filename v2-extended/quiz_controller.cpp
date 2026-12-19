// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// quiz_controller.cpp - Math Dash game logic
#include "quiz_controller.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

QuizController::QuizController(AnswerButtons &b, LevelKnob *k, FeedbackPanel &p, GameScreen &s)
    : buttons(b), knob(k), panel(p), screen(s) {}

const char *QuizController::stateName(State s)
{
    switch (s)
    {
    case State::TITLE: return "TITLE";
    case State::COUNTDOWN: return "COUNTDOWN";
    case State::QUESTION: return "QUESTION";
    case State::FEEDBACK: return "FEEDBACK";
    case State::GAME_OVER: return "GAME_OVER";
    }
    return "?";
}

static const char *resultName(Result r)
{
    return r == Result::CORRECT ? "OK" : (r == Result::WRONG ? "WRONG" : "TIME");
}

static const char *answerName(Choice c, bool trueFalse)
{
    if (c == Choice::LEFT) return trueFalse ? "TRUE" : "1st";
    if (c == Choice::RIGHT) return trueFalse ? "FALSE" : "2nd";
    return "NONE";
}

void QuizController::begin()
{
    printf("# Math Dash ready\n");
    printHelp();
    if (knob)
        startLevel = knob->getLevel();
    enterTitle();
}

void QuizController::setState(State next)
{
    printf("# t=%lu state %s -> %s\n", (unsigned long)Timer::now(), stateName(state), stateName(next));
    state = next;
}

// ---------- update loop ----------

void QuizController::update()
{
    buttons.update();
    panel.update();
    pollSerial();

    Choice c = buttons.read();
    switch (state)
    {
    case State::TITLE: updateTitle(c); break;
    case State::COUNTDOWN: updateCountdown(); break;
    case State::QUESTION: updateQuestion(c); break;
    case State::FEEDBACK: updateFeedback(c); break;
    case State::GAME_OVER: updateGameOver(c); break;
    }
}

// ---------- TITLE ----------

void QuizController::enterTitle()
{
    panel.allOff();
    titleShowsBest = false;
    screen.drawTitle(startLevel, best, titleShowsBest);
    titleTimer.start();
    setState(State::TITLE);
}

void QuizController::updateTitle(Choice c)
{
    // Starting level: from the knob if fitted, otherwise the left button cycles 1..5
    if (knob)
    {
        if (knob->update())
        {
            startLevel = knob->getLevel();
            screen.drawTitle(startLevel, best, titleShowsBest);
            printf("# start level %u\n", startLevel);
        }
    }
    else if (c == Choice::LEFT)
    {
        startLevel = startLevel % MAX_LEVEL + 1;
        screen.drawTitle(startLevel, best, titleShowsBest);
        printf("# start level %u\n", startLevel);
        return;
    }

    // Second line alternates between the instructions and the best score
    if (titleTimer.expired(TITLE_SWAP_MS))
    {
        titleTimer.start();
        titleShowsBest = !titleShowsBest;
        screen.drawTitle(startLevel, best, titleShowsBest);
    }

    bool startPressed = knob ? (c != Choice::NONE) : (c == Choice::RIGHT || c == Choice::BOTH);
    if (startPressed)
        enterCountdown();
}

// ---------- COUNTDOWN ----------

void QuizController::enterCountdown()
{
    score = 0;
    streak = 0;
    lives = MAX_LIVES;
    correctCount = 0;
    questionNumber = 0;
    level = startLevel;
    windowMs = windowForLevel(level);

    countdownStep = 3;
    screen.drawCountdown(countdownStep);
    panel.countdownStep(countdownStep);
    countdownTimer.start();
    setState(State::COUNTDOWN);
}

void QuizController::updateCountdown()
{
    uint32_t stepMs = (countdownStep == 0) ? GO_MS : COUNTDOWN_STEP_MS;
    if (!countdownTimer.expired(stepMs))
        return;
    countdownStep--;
    if (countdownStep >= 0)
    {
        screen.drawCountdown(countdownStep);
        panel.countdownStep(countdownStep);
        countdownTimer.start();
    }
    else
    {
        nextQuestion();
    }
}

// ---------- QUESTION ----------

void QuizController::nextQuestion()
{
    current = QuestionGenerator::next(level);
    questionNumber++;
    screen.drawQuestion(current);
    screen.drawStatus(100, score, lives);
    panel.questionStarted();
    // Start timing after the screen is drawn so drawing time is not counted against the player.
    questionTimer.start();
    statusTimer.start();
    tickTimer.start();
    setState(State::QUESTION);
}

void QuizController::updateQuestion(Choice c)
{
    uint32_t elapsed = questionTimer.elapsed();

    if (c == Choice::LEFT || c == Choice::RIGHT)
    {
        bool correct = (c == Choice::LEFT) == current.leftIsCorrect;
        finishQuestion(correct ? Result::CORRECT : Result::WRONG, c, elapsed);
        return;
    }
    if (c == Choice::BOTH)
        printf("# both buttons pressed - ignored\n");

    if (elapsed >= windowMs)
    {
        finishQuestion(Result::TIMEOUT, Choice::NONE, windowMs);
        return;
    }

    uint32_t remaining = windowMs - elapsed;
    if (statusTimer.expired(STATUS_REDRAW_MS))
    {
        statusTimer.start();
        unsigned pct = remaining * 100 / windowMs;
        screen.drawStatus(pct, score, lives);
        panel.setTimeLeft(pct);
    }
    if (remaining <= TICK_ZONE_MS && tickTimer.expired(TICK_MS))
    {
        tickTimer.start();
        panel.tick();
    }
}

void QuizController::finishQuestion(Result r, Choice c, uint32_t reactionMs)
{
    unsigned askedLevel = level;
    unsigned points = 0;
    unsigned mult = 1;
    statQuestions++;

    if (r == Result::CORRECT)
    {
        streak++;
        correctCount++;
        statCorrect++;
        statReactionSum += reactionMs;
        unsigned base = 10 - (8 * reactionMs) / windowMs; // 10 when instant, 2 at the deadline
        if (base < 2) base = 2;
        mult = multiplier();
        points = base * mult;
        score += points;
        panel.showCorrect();
    }
    else
    {
        streak = 0;
        if (lives > 0) lives--;
        panel.showWrong();
    }
    screen.drawResult(r, points, mult, reactionMs, current);

    // CSV log line: q,level,question,answer,result,reaction_ms,score,t_ms
    printf("%u,%u,%s,%s,%s,%lu,%u,%lu\n", questionNumber, askedLevel, current.text,
           answerName(c, current.trueFalse), resultName(r), (unsigned long)reactionMs, score,
           (unsigned long)Timer::now());

    // One level up every 3 correct answers
    unsigned newLevel = startLevel + correctCount / 3;
    if (newLevel > MAX_LEVEL) newLevel = MAX_LEVEL;
    if (newLevel != level)
    {
        level = newLevel;
        windowMs = windowForLevel(level);
        printf("# level up: %u (window %lu ms)\n", level, (unsigned long)windowMs);
    }

    feedbackPressNoted = false;
    feedbackTimer.start();
    setState(State::FEEDBACK);
}

// ---------- FEEDBACK ----------

void QuizController::updateFeedback(Choice c)
{
    if (c != Choice::NONE && !feedbackPressNoted)
    {
        printf("# press during feedback - ignored\n");
        feedbackPressNoted = true;
    }
    if (!feedbackTimer.expired(FEEDBACK_MS))
        return;
    if (lives == 0)
        enterGameOver();
    else
        nextQuestion();
}

// ---------- GAME_OVER ----------

void QuizController::enterGameOver()
{
    bool newBest = score > best;
    if (newBest)
        best = score;
    screen.drawGameOver(score, best, newBest);
    if (newBest)
        panel.playNewBest();
    else
        panel.playGameOver();
    blinkTimer.start();
    gameOverTimer.start();
    printf("# game over: score %u, best %u%s\n", score, best, newBest ? " (new best)" : "");
    setState(State::GAME_OVER);
}

void QuizController::updateGameOver(Choice c)
{
    if (blinkTimer.expired(BLINK_MS))
    {
        blinkTimer.start();
        blinkPhase = !blinkPhase;
        panel.gameOverBlink(blinkPhase);
    }
    // Ignore presses for 1 s so a late answer press does not skip the score screen
    if (c != Choice::NONE && gameOverTimer.expired(GAME_OVER_LOCK_MS))
        enterTitle();
}

// ---------- USB serial commands ----------

void QuizController::pollSerial()
{
    int ch;
    while ((ch = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT)
    {
        if (ch == '\r' || ch == '\n')
        {
            if (cmdLen > 0)
            {
                cmd[cmdLen] = 0;
                handleCommand(cmd);
                cmdLen = 0;
            }
        }
        else if (cmdLen < sizeof cmd - 1)
        {
            cmd[cmdLen++] = (char)tolower(ch);
        }
    }
}

void QuizController::handleCommand(char *line)
{
    if (strcmp(line, "start") == 0)
    {
        if (state == State::TITLE || state == State::GAME_OVER)
            enterCountdown();
        else
            printf("# start ignored: a game is running\n");
    }
    else if (strncmp(line, "level", 5) == 0)
    {
        int n = atoi(line + 5);
        if (n < 1 || n > (int)MAX_LEVEL)
        {
            printf("# level must be 1 to 5\n");
            return;
        }
        startLevel = (unsigned)n;
        printf("# start level %u\n", startLevel);
        if (state == State::TITLE)
            screen.drawTitle(startLevel, best, titleShowsBest);
    }
    else if (strcmp(line, "stats") == 0)
        printStats();
    else if (strcmp(line, "help") == 0)
        printHelp();
    else
        printf("# unknown command: %s (type help)\n", line);
}

void QuizController::printStats() const
{
    unsigned accuracy = statQuestions ? statCorrect * 100 / statQuestions : 0;
    unsigned long meanMs = statCorrect ? statReactionSum / statCorrect : 0;
    printf("# stats: questions=%u correct=%u accuracy=%u%% mean_reaction_ms=%lu best=%u\n",
           statQuestions, statCorrect, accuracy, meanMs, best);
}

void QuizController::printHelp() const
{
    printf("# buttons on title screen: left = change level, right = start\n");
    printf("# commands: start | level N (1-5) | stats | help\n");
    printf("q,level,question,answer,result,reaction_ms,score,t_ms\n");
}
