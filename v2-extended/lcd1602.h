// ---------------------------------------------------------------------------
// Math Dash v2 (extended version)
// The core design (game states, buttons, LEDs, LCD, timer, serial log) follows my
// v1-core version. This extended version was developed with help from Claude
// (Anthropic's AI assistant): speed bonus, streak multiplier, levels, custom LCD
// characters, countdown, serial commands, CSV log and error handling.
// ---------------------------------------------------------------------------
// lcd1602.h - OUTPUT class: 16x2 character LCD (HD44780) behind a PCF8574 I2C backpack
#ifndef LCD1602_H
#define LCD1602_H

#include <stdint.h>

class Lcd1602
{
public:
    static constexpr int COLS = 16;
    static constexpr int ROWS = 2;

    // Finds the backpack at 0x27 or 0x3F and initialises the display. Returns false if not found.
    bool init();
    uint8_t address() const { return addr; }

    void clear();
    void setCursor(int col, int row);
    void writeChar(char c);
    void print(const char *text);
    void printLine(int row, const char *text); // writes exactly 16 characters, padded with spaces
    void createChar(uint8_t slot, const uint8_t rows[8]); // slot 0..7

private:
    uint8_t addr = 0x27;
    static constexpr uint8_t BACKLIGHT = 0x08;
    static constexpr uint8_t ENABLE = 0x04;
    static constexpr uint8_t RS = 0x01;

    void expanderWrite(uint8_t data);
    void pulseEnable(uint8_t data);
    void write4(uint8_t nibbleAndFlags);
    void send(uint8_t value, uint8_t mode);
    void command(uint8_t cmd) { send(cmd, 0); }
};

#endif
