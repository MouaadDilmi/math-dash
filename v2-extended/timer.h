// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// timer.h - non-blocking millisecond timer
#ifndef MD_TIMER_H
#define MD_TIMER_H

#include "pico/stdlib.h"

class Timer
{
private:
    uint32_t startMs;

public:
    Timer() { start(); }

    static uint32_t now() { return to_ms_since_boot(get_absolute_time()); }

    void start() { startMs = now(); }
    uint32_t elapsed() const { return now() - startMs; }
    bool expired(uint32_t ms) const { return elapsed() >= ms; }
};

#endif
