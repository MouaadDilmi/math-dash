// timer.h - TIMER class (Week 13 style): non-blocking timing with start() and expired()
#ifndef TIMER_H
#define TIMER_H

#include "pico/stdlib.h"

class TIMER
{
private:
    unsigned int startTime;

public:
    TIMER() { start(); }

    // Remember the current time
    void start() { startTime = to_ms_since_boot(get_absolute_time()); }

    // Milliseconds since start()
    unsigned int elapsed() { return to_ms_since_boot(get_absolute_time()) - startTime; }

    // True once at least ms milliseconds have passed since start()
    bool expired(unsigned int ms) { return elapsed() >= ms; }
};

#endif
