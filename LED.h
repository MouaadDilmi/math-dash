// LED.h - LED (on/off) and DIMMABLE_LED (PWM brightness)
// Same interface as the Week 13 LED.h: setState() and setBrightness()
#ifndef LED_H
#define LED_H

#include "pico/stdlib.h"
#include "hardware/pwm.h"

class LED
{
private:
    unsigned int pin;

public:
    LED(unsigned int p) : pin(p)
    {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
        setState(false);
    }

    void setState(bool on)
    {
        gpio_put(pin, on);
    }
};

class DIMMABLE_LED
{
private:
    unsigned int pin;
    unsigned int slice;
    unsigned int channel;

public:
    DIMMABLE_LED(unsigned int p) : pin(p)
    {
        gpio_set_function(pin, GPIO_FUNC_PWM);
        slice = pwm_gpio_to_slice_num(pin);
        channel = pwm_gpio_to_channel(pin);
        pwm_set_wrap(slice, 99); // counts 0..99, so the level is a percentage
        pwm_set_chan_level(slice, channel, 0);
        pwm_set_enabled(slice, true);
    }

    // percent: 0 = off, 100 = full brightness
    void setBrightness(unsigned int percent)
    {
        if (percent > 100)
            percent = 100;
        pwm_set_chan_level(slice, channel, percent);
    }
};

#endif
