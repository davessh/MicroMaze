#ifndef LCD_H_
#define LCD_H_

#include <avr/io.h>
#include <stdint.h>


#define LCD_PORT    PORTC
#define LCD_DDR     DDRC

#define LCD_RS      PC0
#define LCD_EN      PC1
#define LCD_D4      PC2
#define LCD_D5      PC3
#define LCD_D6      PC4
#define LCD_D7      PC5


#define LCD_CLEAR_DISPLAY      0x01
#define LCD_RETURN_HOME        0x02
#define LCD_ENTRY_MODE         0x06
#define LCD_DISPLAY_ON         0x0C
#define LCD_DISPLAY_OFF        0x08
#define LCD_FUNCTION_SET_4BIT  0x28


void lcd_init(void);
void lcd_send_command(uint8_t command);
void lcd_write_character(char character);
void lcd_write_word(const char *word);
void lcd_create_character(uint8_t location, const uint8_t pattern[8]);
void lcd_clear(void);
void lcd_goto_xy(uint8_t row, uint8_t col);

#endif
