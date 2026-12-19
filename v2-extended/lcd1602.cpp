// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// lcd1602.cpp - HD44780 in 4-bit mode through a PCF8574 I2C expander.
// Backpack wiring (standard): P0 = RS, P1 = RW, P2 = EN, P3 = backlight, P4..P7 = D4..D7.
#include "lcd1602.h"
#include "pins.h"
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include <string.h>

#define LCD_I2C i2c0

void Lcd1602::expanderWrite(uint8_t data)
{
    uint8_t b = data | BACKLIGHT;
    i2c_write_timeout_us(LCD_I2C, addr, &b, 1, false, 2000);
}

void Lcd1602::pulseEnable(uint8_t data)
{
    expanderWrite(data | ENABLE);
    sleep_us(1);
    expanderWrite(data & ~ENABLE);
    sleep_us(50); // commands need >37 us to settle
}

void Lcd1602::write4(uint8_t nibbleAndFlags)
{
    expanderWrite(nibbleAndFlags);
    pulseEnable(nibbleAndFlags);
}

void Lcd1602::send(uint8_t value, uint8_t mode)
{
    write4((value & 0xF0) | mode);
    write4(((value << 4) & 0xF0) | mode);
}

bool Lcd1602::init()
{
    i2c_init(LCD_I2C, 100 * 1000);
    gpio_set_function(PIN_LCD_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_LCD_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_LCD_SDA);
    gpio_pull_up(PIN_LCD_SCL);

    // Find the backpack: most use 0x27, some use 0x3F
    const uint8_t candidates[] = {0x27, 0x3F};
    bool found = false;
    for (uint8_t a : candidates)
    {
        uint8_t dummy = 0;
        if (i2c_write_timeout_us(LCD_I2C, a, &dummy, 1, false, 2000) >= 0)
        {
            addr = a;
            found = true;
            break;
        }
    }
    if (!found)
        return false;

    // Power-up sequence from the HD44780 datasheet (runs once at boot)
    sleep_ms(50);
    expanderWrite(0);
    sleep_ms(10);
    write4(0x30);
    sleep_ms(5);
    write4(0x30);
    sleep_us(150);
    write4(0x30);
    sleep_us(150);
    write4(0x20); // switch to 4-bit mode

    command(0x28); // function set: 4-bit, 2 lines, 5x8 font
    command(0x0C); // display on, cursor off, blink off
    clear();
    command(0x06); // entry mode: move cursor right
    return true;
}

void Lcd1602::clear()
{
    command(0x01);
    sleep_ms(2); // clear takes about 1.5 ms
}

void Lcd1602::setCursor(int col, int row)
{
    static const uint8_t rowOffset[] = {0x00, 0x40};
    if (row < 0) row = 0;
    if (row > 1) row = 1;
    command(0x80 | (col + rowOffset[row]));
}

void Lcd1602::writeChar(char c) { send((uint8_t)c, RS); }

void Lcd1602::print(const char *text)
{
    while (*text)
        writeChar(*text++);
}

void Lcd1602::printLine(int row, const char *text)
{
    char line[COLS];
    size_t n = strlen(text);
    for (int i = 0; i < COLS; i++)
        line[i] = (i < (int)n) ? text[i] : ' ';
    setCursor(0, row);
    for (int i = 0; i < COLS; i++)
        writeChar(line[i]);
}

void Lcd1602::createChar(uint8_t slot, const uint8_t rows[8])
{
    command(0x40 | ((slot & 0x07) << 3));
    for (int i = 0; i < 8; i++)
        send(rows[i], RS);
}
