// button.h - BUTTON class (Week 12/13 style)
// Wired between a GPIO and GND; the internal pull-up makes a press read LOW.
#ifndef BUTTON_H
#define BUTTON_H

#include "pico/stdlib.h"

enum ButtonState { DOWN = 0, UP = 1 };

class BUTTON
{
private:
    unsigned int pin;
    ButtonState previous;
    bool just_pressed = false;
    bool just_released = false;
    unsigned int lastChange = 0; // time of the last accepted change (for debouncing)

public:
    BUTTON(unsigned int p) : pin(p)
    {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
        previous = (ButtonState)gpio_get(pin);
    }

    // Call once per loop
    void update()
    {
        just_pressed = false;
        just_released = false;
        ButtonState current = (ButtonState)gpio_get(pin);
        unsigned int now = to_ms_since_boot(get_absolute_time());

        // Accept a change only if 20 ms have passed since the last one (ignores contact bounce)
        if (current != previous && now - lastChange >= 20)
        {
            just_pressed = (previous == UP && current == DOWN);
            just_released = (previous == DOWN && current == UP);
            previous = current;
            lastChange = now;
        }
    }

    bool justPressed() { return just_pressed; }
    bool justReleased() { return just_released; }
};

#endif
