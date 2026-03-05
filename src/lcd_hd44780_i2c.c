/*
    Here are some cyrillic symbols that you can use in your code

    uint8_t symD[8]   = { 0x07, 0x09, 0x09, 0x09, 0x09, 0x1F, 0x11 }; // Д
    uint8_t symZH[8]  = { 0x11, 0x15, 0x15, 0x0E, 0x15, 0x15, 0x11 }; // Ж
    uint8_t symI[8]   = { 0x11, 0x11, 0x13, 0x15, 0x19, 0x11, 0x11 }; // И
    uint8_t symL[8]   = { 0x0F, 0x09, 0x09, 0x09, 0x09, 0x11, 0x11 }; // Л
    uint8_t symP[8]   = { 0x1F, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11 }; // П
    uint8_t symSHi[8] = { 0x10, 0x15, 0x15, 0x15, 0x15, 0x1F, 0x03 }; // Щ
    uint8_t symJU[8]  = { 0x12, 0x15, 0x15, 0x1D, 0x15, 0x15, 0x12 }; // Ю
    uint8_t symJA[8]  = { 0x0F, 0x11, 0x11, 0x0F, 0x05, 0x09, 0x11 }; // Я
*/

#include "stdlib.h"
#include "string.h"

#ifdef LCD_USE_FREERTOS
#include "FreeRTOS.h"
#include "task.h"
#endif

#include "lcd_hd44780_i2c.h"

static uint8_t buffer[4] = {0x00};

struct lcd_ctx* lcd_ctx;

static bool lcd_write_byte(uint8_t rsRwBits, uint8_t* data);

/**
 * @brief  Turn display on and init it params
 * @note   We gonna make init steps according to datasheep page 46.
 *         There are 4 steps to turn 4-bits mode on,
 *         then we send initial params.
 * @param  ctx I2C struct to which display is connected
 * @return         true if success
 */
bool lcd_init(struct lcd_ctx* ctx) {

    uint8_t lcdData = 0;
    lcd_ctx = ctx;

    lcd_ctx->delay_ms(15U);

    // 8-bit mode is used default
    buffer[0] = LCD_BIT_E_LATCH | (LCD_MODE_8BITS << 4);
    buffer[1] = (LCD_MODE_8BITS << 4);

    /* First 3 steps of init cycles. They are the same. */
    for (uint8_t i = 0; i < 3; ++i) {
        if (lcd_ctx->i2c_master_tx(lcd_ctx->hi2c, lcd_ctx->address, buffer, 2U)) {
            return false;
        }

#ifdef LCD_USE_FREERTOS
        TickType_t xLastWakeTime;
        xLastWakeTime = xTaskGetTickCount();
#endif  
        if (i == 1) {
            // For the last cycle delay is less then 1 ms (100us by datasheet)
#ifdef LCD_USE_FREERTOS
            vTaskDelayUntil(&xLastWakeTime, (TickType_t)1);
#else
            lcd_ctx->delay_ms(1U);
#endif
        } else {
            // For first 2 cycles delay is less then 5ms (4100us by datasheet)
#ifdef LCD_USE_FREERTOS
            vTaskDelayUntil(&xLastWakeTime, (TickType_t)5);
#else
            lcd_ctx->delay_ms(5U);
#endif
        }
    }

    /* Lets turn to 4-bit at least */
    buffer[0] = LCD_BIT_BACKIGHT_ON | LCD_BIT_E_LATCH | (LCD_MODE_4BITS << 4);
    buffer[1] = LCD_BIT_BACKIGHT_ON | (LCD_MODE_4BITS << 4);

    lcd_ctx->backlight = LCD_BIT_BACKIGHT_ON;

    if (lcd_ctx->i2c_master_tx(lcd_ctx->hi2c, lcd_ctx->address, 
        (uint8_t*)buffer, 2U)) {
        return false;
    }

    /* Lets set display params */
    /* First of all lets set display size */
    lcdData = LCD_MODE_4BITS | LCD_BIT_5x8DOTS;

    if (lcd_ctx->lines > 1) {
        lcdData |= LCD_BIT_2LINE;
    }

    lcd_write_byte(LCD_BIT_RS_CMD, &lcdData);

    /* Now lets set display, cursor and blink all on */
    lcdDisplayOn();

    /* Set cursor moving to the right */
    lcdCursorDirToRight();

    /* Clear display and Set cursor at Home */
    lcdDisplayClear();
    lcdCursorHome();

    return true;
}

/**
 * @brief  Send command to display
 * @param  command  One of listed in LCDCommands enum
 * @param  action   LCD_PARAM_SET or LCD_PARAM_UNSET
 * @return          true if success
 */
bool lcd_command(lcd_commands command, lcd_params_actions action) {
    uint8_t lcdData = 0x00;

    /* First of all lest store the command */
    switch (action) {
        case LCD_PARAM_SET:
            switch (command) {
                case LCD_DISPLAY:
                    lcd_ctx->modeBits |=  LCD_BIT_DISPLAY_ON;
                    break;

                case LCD_CURSOR:
                    lcd_ctx->modeBits |= LCD_BIT_CURSOR_ON;
                    break;

                case LCD_CURSOR_BLINK:
                    lcd_ctx->modeBits |= LCD_BIT_BLINK_ON;
                    break;

                case LCD_CLEAR:
                    lcdData = LCD_BIT_DISP_CLEAR;

                    if (lcd_write_byte(LCD_BIT_RS_CMD, &lcdData) == false) {
                        return false;
                    } else {
#ifdef LCD_USE_FREERTOS
                        vTaskDelay(2);
#else
                        lcd_ctx->delay_ms(2U);
#endif
                        return true;
                    }

                case LCD_CURSOR_HOME:
                    lcdData = LCD_BIT_CURSOR_HOME;

                    if (lcd_write_byte(LCD_BIT_RS_CMD, &lcdData) == false) {
                        return false;
                    } else {
#ifdef LCD_USE_FREERTOS
                        vTaskDelay(2);
#else
                        lcd_ctx->delay_ms(2U);
#endif
                        return true;
                    }

                case LCD_CURSOR_DIR_RIGHT:
                    lcd_ctx->entryBits |= LCD_BIT_CURSOR_DIR_RIGHT;
                    break;

                case LCD_CURSOR_DIR_LEFT:
                    lcd_ctx->entryBits |= LCD_BIT_CURSOR_DIR_LEFT;
                    break;

                case LCD_DISPLAY_SHIFT:
                    lcd_ctx->entryBits |= LCD_BIT_DISPLAY_SHIFT;
                    break;

                default:
                    return false;
            }

            break;

        case LCD_PARAM_UNSET:
            switch (command) {
                case LCD_DISPLAY:
                    lcd_ctx->modeBits &= ~LCD_BIT_DISPLAY_ON;
                    break;

                case LCD_CURSOR:
                    lcd_ctx->modeBits &= ~LCD_BIT_CURSOR_ON;
                    break;

                case LCD_CURSOR_BLINK:
                    lcd_ctx->modeBits &= ~LCD_BIT_BLINK_ON;
                    break;

                case LCD_CURSOR_DIR_RIGHT:
                    lcd_ctx->entryBits &= ~LCD_BIT_CURSOR_DIR_RIGHT;
                    break;

                case LCD_CURSOR_DIR_LEFT:
                    lcd_ctx->entryBits &= ~LCD_BIT_CURSOR_DIR_LEFT;
                    break;

                case LCD_DISPLAY_SHIFT:
                    lcd_ctx->entryBits &= ~LCD_BIT_DISPLAY_SHIFT;
                    break;

                default:
                    return false;
            }

            break;

        default:
            return false;
    }

    /* Now lets send the command */
    switch (command) {
        case LCD_DISPLAY:
        case LCD_CURSOR:
        case LCD_CURSOR_BLINK:
            lcdData = LCD_BIT_DISPLAY_CONTROL | lcd_ctx->modeBits;
            break;

        case LCD_CURSOR_DIR_RIGHT:
        case LCD_CURSOR_DIR_LEFT:
        case LCD_DISPLAY_SHIFT:
            lcdData = LCD_BIT_ENTRY_MODE | lcd_ctx->entryBits;
            break;

        default:
            break;
    }

    return lcd_write_byte(LCD_BIT_RS_CMD, &lcdData);
}

/**
 * @brief  Turn display's Backlight On or Off
 * @param  command LCD_BIT_BACKIGHT_ON to turn display On
 *                 LCD_BIT_BACKIGHT_OFF (or 0x00) to turn display Off
 * @return         true if success
 */
bool lcd_backlight(uint8_t command) {
    lcd_ctx->backlight = command;

    if (lcd_ctx->i2c_master_tx(lcd_ctx->hi2c, lcd_ctx->address, 
        &lcd_ctx->backlight, 1U)) {
            return false;
        }

    return true;
}

/**
 * @brief  Set cursor position on the display
 * @param  line   counting from 0
 * @param  column counting from 0
 * @return        true if success
 */
bool lcd_cursor_position_set(uint8_t line, uint8_t column) {
    // We will setup offsets for 4 lines maximum
    static const uint8_t lineOffsets[4] = { 0x00, 0x40, 0x14, 0x54 };

    if ( line >= lcd_ctx->lines ) {
        line = lcd_ctx->lines - 1;
    }

    uint8_t lcdCommand = LCD_BIT_SETDDRAMADDR | (column + lineOffsets[line]);

    return lcd_write_byte(LCD_BIT_RS_CMD, &lcdCommand);
}

/**
 * @brief  Print string from cursor position
 * @param  data   Pointer to string
 * @param  length Number of symbols to print
 * @return        true if success
 */
bool lcd_print_str(char* data, uint8_t length) {
    for (uint8_t i = 0; i < length; ++i) {
        if (lcd_write_byte(LCD_BIT_RS_DATA, (uint8_t*)(data+i)) == false) {
            return false;
        }
    }

    return true;
}

/**
 * @brief  Print single char at cursor position
 * @param  data Symbol to print
 * @return      true if success
 */
bool lcd_print_char(char* data) {
    return lcd_write_byte(LCD_BIT_RS_DATA, (uint8_t*) data);
}


/**
 * @brief Loading custom Chars to one of the 8 cells in CGRAM
 * @note  You can create your custom chars according to
 *        documentation page 15.
 *        It consists of array of 8 bytes.
 *        Each byte is line of dots. Lower bits are dots.
 * @param  cell     Number of cell from 0 to 7 where to upload
 * @param  charMap  Pointer to Array of dots
 *                  Example: { 0x07, 0x09, 0x09, 0x09, 0x09, 0x1F, 0x11 }
 * @return          true if success
 */
bool lcd_load_custom_char(uint8_t cell, uint8_t* charMap) {

    // Stop, if trying to load to incorrect cell
    if (cell > 7) {
        return false;
    }

    uint8_t lcdCommand = LCD_BIT_SETCGRAMADDR | (cell << 3);

    if (lcd_write_byte(LCD_BIT_RS_CMD, &lcdCommand) == false) {
        return false;
    }

    for (uint8_t i = 0; i < 8; ++i) {
        if (lcd_write_byte(LCD_BIT_RS_DATA, &charMap[i]) == false) {
            return false;
        }
    }

    return true;
}

/**
 * @brief  Local function to send data to display
 * @param  rsRwBits State of RS and R/W bits
 * @param  data     Pointer to byte to send
 * @return          true if success
 */
static bool lcd_write_byte(uint8_t rsRwBits, uint8_t* data) {

    /* Higher 4 bits*/
    // Send data and set strobe
    buffer[0] = rsRwBits | LCD_BIT_E_LATCH | lcd_ctx->backlight | (*data & 0xF0);
    // Turning strobe off
    buffer[1] = rsRwBits | lcd_ctx->backlight | (*data & 0xF0);              

    /* Lower 4 bits*/
    // Send data and set strobe
    buffer[2] = rsRwBits | LCD_BIT_E_LATCH | lcd_ctx->backlight | ((*data << 4) & 0xF0);
    // Turning strobe off
    buffer[3] = rsRwBits | lcd_ctx->backlight | ((*data << 4) & 0xF0);              

    if (lcd_ctx->i2c_master_tx(lcd_ctx->hi2c, lcd_ctx->address, 
        (uint8_t*)buffer, 4U)) {
            return false;
        }
    
    return true;
}
