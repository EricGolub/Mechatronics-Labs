/*
 * lab10_spi_max7221.cpp — MEMS 1049 Lab 10 (SPI, MAX7221, two CC 7-seg)
 * Demo date: 4/10/2026 — month 1 s, day 1 s, blank 2 s, repeat.
 *
 * SPI: MOSI PB3, SCK PB5, CS/LOAD PB2 (SS). MAX7221 DIN, CLK, CS per datasheet.
 * ISET → 10kΩ to GND. F_CPU must match fuses (1 MHz default here).
 */

#undef F_CPU
#define F_CPU 1000000UL

#if !defined(__AVR_ATmega328P__) && !defined(__AVR_ATmega328PA__)
#define __AVR_ATmega328P__ 1
#endif

#include <avr/io.h>
#include <stdint.h>
#include <util/delay.h>

/* Demo presentation date (Lab 10 Part 3) */
#define DEMO_MONTH 4U
#define DEMO_DAY   10U

#define MAX_DIGIT0_REG 0x01U /* MAX7219 digit 0 (often right physical digit) */
#define MAX_DIGIT1_REG 0x02U

#define MAX_DECODE_MODE  0x09U
#define MAX_INTENSITY    0x0AU
#define MAX_SCAN_LIMIT   0x0BU
#define MAX_SHUTDOWN     0x0CU
#define MAX_DISPLAY_TEST 0x0FU

#define CODEB_BLANK 0x0FU

static void max7221_write(uint8_t addr, uint8_t data)
{
	PORTB &= (uint8_t)~(1 << PB2);
	SPDR = addr;
	while (!(SPSR & (uint8_t)(1 << SPIF)))
		;
	SPDR = data;
	while (!(SPSR & (uint8_t)(1 << SPIF)))
		;
	PORTB |= (uint8_t)(1 << PB2);
}

static void spi_master_init(void)
{
	DDRB = (uint8_t)((1 << DDB3) | (1 << DDB5) | (1 << DDB2)); /* MOSI, SCK, SS */
	PORTB |= (uint8_t)(1 << PB2); /* CS idle high */
	PRR &= (uint8_t)~(1 << PRSPI);
	SPCR = (uint8_t)((1 << SPE) | (1 << MSTR) | (1 << SPR0)); /* enable, master, /16 */
	SPSR &= (uint8_t)~(1 << SPI2X);
}

static void max7221_init(void)
{
	max7221_write(MAX_SHUTDOWN, 0x01U); /* exit shutdown */
	max7221_write(MAX_DISPLAY_TEST, 0x00U);
	max7221_write(MAX_DECODE_MODE, 0x03U); /* Code B digit 0 and 1 */
	max7221_write(MAX_SCAN_LIMIT, 0x01U); /* digits 0–1 only */
	max7221_write(MAX_INTENSITY, 0x08U);
	max7221_write(MAX_DIGIT0_REG, CODEB_BLANK);
	max7221_write(MAX_DIGIT1_REG, CODEB_BLANK);
}

static void show_two_digits_bcd(uint8_t tens, uint8_t ones)
{
	max7221_write(MAX_DIGIT0_REG, ones & 0x0FU);
	max7221_write(MAX_DIGIT1_REG, tens & 0x0FU);
}

static void show_blank(void)
{
	max7221_write(MAX_DIGIT0_REG, CODEB_BLANK);
	max7221_write(MAX_DIGIT1_REG, CODEB_BLANK);
}

int main(void)
{
	spi_master_init();
	max7221_init();

	for (;;)
	{
		show_two_digits_bcd(0U, DEMO_MONTH);
		_delay_ms(1000);

		show_two_digits_bcd((uint8_t)(DEMO_DAY / 10U), (uint8_t)(DEMO_DAY % 10U));
		_delay_ms(1000);

		show_blank();
		_delay_ms(2000);
	}
}
