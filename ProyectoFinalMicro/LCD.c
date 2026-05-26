#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "LCD.h"
#include <util/delay.h>


#define LCD_DATA_MASK ((1 << LCD_D4) | (1 << LCD_D5) | (1 << LCD_D6) | (1 << LCD_D7))


static void lcd_enable_pulse(void)
{
	LCD_PORT |= (1 << LCD_EN);
	_delay_us(1);
	LCD_PORT &= ~(1 << LCD_EN);
	_delay_us(100);
}


static void lcd_send_nibble(uint8_t nibble)
{

	LCD_PORT &= ~LCD_DATA_MASK;


	if (nibble & 0x01) LCD_PORT |= (1 << LCD_D4);
	if (nibble & 0x02) LCD_PORT |= (1 << LCD_D5);
	if (nibble & 0x04) LCD_PORT |= (1 << LCD_D6);
	if (nibble & 0x08) LCD_PORT |= (1 << LCD_D7);

	lcd_enable_pulse();
}


void lcd_init(void)
{

	LCD_DDR |= (1 << LCD_RS) |
			   (1 << LCD_EN) |
			   (1 << LCD_D4) |
			   (1 << LCD_D5) |
			   (1 << LCD_D6) |
			   (1 << LCD_D7);


	LCD_PORT &= ~(1 << LCD_RS);
	LCD_PORT &= ~(1 << LCD_EN);

	_delay_ms(50);


	lcd_send_nibble(0x03);
	_delay_ms(5);

	lcd_send_nibble(0x03);
	_delay_ms(5);

	lcd_send_nibble(0x03);
	_delay_ms(1);

	lcd_send_nibble(0x02);
	_delay_ms(1);


	lcd_send_command(LCD_FUNCTION_SET_4BIT);
	lcd_send_command(LCD_DISPLAY_ON);
	lcd_send_command(LCD_ENTRY_MODE);
	lcd_clear();
}


void lcd_send_command(uint8_t command)
{
	LCD_PORT &= ~(1 << LCD_RS);

	lcd_send_nibble(command >> 4);
	lcd_send_nibble(command & 0x0F);

	_delay_ms(2);
}


void lcd_write_character(char character)
{
	LCD_PORT |= (1 << LCD_RS);

	lcd_send_nibble(character >> 4);
	lcd_send_nibble(character & 0x0F);

	_delay_us(100);
}


void lcd_write_word(const char *word)
{
	while (*word != '\0')
	{
		lcd_write_character(*word);
		word++;
	}
}

void lcd_create_character(uint8_t location, const uint8_t pattern[8])
{
	uint8_t i = 0;

	location &= 0x07;

	lcd_send_command(0x40 | (location << 3));

	for (i = 0; i < 8; i++)
	{
		lcd_write_character((char)pattern[i]);
	}

	lcd_send_command(0x80);
}


void lcd_clear(void)
{
	lcd_send_command(LCD_CLEAR_DISPLAY);
	_delay_ms(2);
}


void lcd_goto_xy(uint8_t row, uint8_t col)
{
	uint8_t row_offsets[] = {0x00, 0x40, 0x14, 0x54};

	if (row > 3)
	{
		row = 0;
	}

	if (col > 19)
	{
		col = 0;
	}

	lcd_send_command(0x80 | (row_offsets[row] + col));
}
