/**
 * Copyright 
 *
 * Optimal+ libriary for LCD display based on HITACHI HD44780U chip.
 */

#ifndef LCD_HD44780_I2C_H
#define LCD_HD44780_I2C_H

/* C++ detection */
#ifdef __cplusplus
extern "C" {
#endif
#include "stdint.h"
#include "stdbool.h"

// pin P0 HD44780 - pin RS LCD1602
#define LCD_BIT_RS_DATA            ((uint8_t)0x01U)  
#define LCD_BIT_RS_CMD             ((uint8_t)0x00U)
// pin P1 HD44780 - pin RW LCD1602
#define LCD_BIT_RW_WRITE           ((uint8_t)0x00U)  
#define LCD_BIT_RW_READ            ((uint8_t)0x02U)
// pin P2 HD44780 - pin E  LCD1602
#define LCD_BIT_E_LATCH            ((uint8_t)0x04U)
// pin P3 HD44780 - trouth VT1 to PIN K LCD1602
#define LCD_BIT_BACKIGHT_ON        ((uint8_t)0x08U)  
#define LCD_BIT_BACKIGHT_OFF       ((uint8_t)0x00U)

#define LCD_MODE_4BITS             ((uint8_t)0x02U)
#define LCD_MODE_8BITS             ((uint8_t)0x03U)
#define LCD_BIT_1LINE              ((uint8_t)0x00U)
#define LCD_BIT_2LINE              ((uint8_t)0x08U)
#define LCD_BIT_4LINE              LCD_BIT_2LINE
#define LCD_BIT_5x8DOTS            ((uint8_t)0x00U)
#define LCD_BIT_5x10DOTS           ((uint8_t)0x04U)
#define LCD_BIT_SETCGRAMADDR       ((uint8_t)0x40U)
#define LCD_BIT_SETDDRAMADDR       ((uint8_t)0x80U)

#define LCD_BIT_DISPLAY_CONTROL    ((uint8_t)0x08U)
#define LCD_BIT_DISPLAY_ON         ((uint8_t)0x04U)
#define LCD_BIT_CURSOR_ON          ((uint8_t)0x02U)
#define LCD_BIT_CURSOR_OFF         ((uint8_t)0x00U)
#define LCD_BIT_BLINK_ON           ((uint8_t)0x01U)
#define LCD_BIT_BLINK_OFF          ((uint8_t)0x00U)

#define LCD_BIT_DISP_CLEAR         ((uint8_t)0x01U)
#define LCD_BIT_CURSOR_HOME        ((uint8_t)0x02U)

#define LCD_BIT_ENTRY_MODE         ((uint8_t)0x04U)
#define LCD_BIT_CURSOR_DIR_RIGHT   ((uint8_t)0x02U)
#define LCD_BIT_CURSOR_DIR_LEFT    ((uint8_t)0x00U)
#define LCD_BIT_DISPLAY_SHIFT      ((uint8_t)0x01U)

// TODO: Update commands with this defines
#define LCD_BIT_CURSOR_SHIFT_MODE  ((uint8_t)0x10U)
#define LCD_BIT_CURSOR_DISP_SHIFT  ((uint8_t)0x08U)
#define LCD_BIT_CURSOR_MOVE        ((uint8_t)0x00U)
#define LCD_BIT_CURSOR_SHIFT_DIR_R ((uint8_t)0x40U)
#define LCD_BIT_CURSOR_SHIFT_DIR_L ((uint8_t)0x00U)

/* Function defines */
#define lcdBacklightOn()           lcd_backlight(LCD_BIT_BACKIGHT_ON)
#define lcdBacklightOff()          lcd_backlight(LCD_BIT_BACKIGHT_OFF)
#define lcdAutoscrollOn()          lcd_command(LCD_DISPLAY_SHIFT, LCD_PARAM_SET)
#define lcdAutoscrollOff()         lcd_command(LCD_DISPLAY_SHIFT, LCD_PARAM_UNSET)
#define lcdDisplayClear()          lcd_command(LCD_CLEAR, LCD_PARAM_SET)
#define lcdDisplayOn()             lcd_command(LCD_DISPLAY, LCD_PARAM_SET)
#define lcdDisplayOff()            lcd_command(LCD_DISPLAY, LCD_PARAM_UNSET)
#define lcdCursorOn()              lcd_command(LCD_CURSOR, LCD_PARAM_SET)
#define lcdCursorOff()             lcd_command(LCD_CURSOR, LCD_PARAM_UNSET)
#define lcdBlinkOn()               lcd_command(LCD_CURSOR_BLINK, LCD_PARAM_SET)
#define lcdBlinkOff()              lcd_command(LCD_CURSOR_BLINK, LCD_PARAM_UNSET)
#define lcdCursorDirToRight()      lcd_command(LCD_CURSOR_DIR_RIGHT, LCD_PARAM_SET)
#define lcdCursorDirToLeft()       lcd_command(LCD_CURSOR_DIR_LEFT, LCD_PARAM_SET)
#define lcdCursorHome()            lcd_command(LCD_CURSOR_HOME, LCD_PARAM_SET)

typedef uint8_t (*i2c_master_transmit_func)(void*, uint8_t, uint8_t*, uint8_t);
typedef void (*delay_ms_func)(uint32_t);

struct lcd_ctx {
    void* hi2c;                // I2C Struct
    uint8_t lines;             // Lines of the display
    uint8_t address;           // I2C address shifted left by 1
    uint8_t backlight;         // Backlight
    uint8_t modeBits;          // Display on/off control bits
    uint8_t entryBits;         // Entry mode set bits
    i2c_master_transmit_func i2c_master_tx;
    delay_ms_func delay_ms;
} ;

typedef enum {
    LCD_PARAM_UNSET = 0,
    LCD_PARAM_SET
} lcd_params_actions;

typedef enum {
    LCD_BACKLIGHT = 0,
    LCD_DISPLAY,
    LCD_CLEAR,
    LCD_CURSOR,
    LCD_CURSOR_BLINK,
    LCD_CURSOR_HOME,
    LCD_CURSOR_DIR_LEFT,
    LCD_CURSOR_DIR_RIGHT,
    LCD_DISPLAY_SHIFT
} lcd_commands;

bool lcd_init(struct lcd_ctx* ctx);
bool lcd_command(lcd_commands command, lcd_params_actions action);
bool lcd_backlight(uint8_t command);
bool lcd_cursor_position_set(uint8_t line, uint8_t column);
bool lcd_print_str(char* data, uint8_t length);
bool lcd_print_char(char* data);
bool lcd_load_custom_char(uint8_t cell, uint8_t* charMap);

/* C++ detection */
#ifdef __cplusplus
}
#endif

#endif
