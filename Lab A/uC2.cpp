/*
 * uC2.cpp — MEMS 1049 Lab A (async serial)
 * PD0 RXD ← µC1 PD1 TXD ; PD1 TXD → µC1 PD0 RXD ; GND common.
 * LEDs active low, left→right on the board: PC5 PC4 PC3 PC2 PC1 PC0 PD2 PD3
 *   = bit7 … bit0 of the received byte (MSB left, LSB right).
 *
 * Receives each byte, displays on LEDs, sends (byte + 1) mod 256.
 * USART matches uC1.cpp (9600 8N1, U2X, F_CPU 1 MHz default).
 */

#undef F_CPU
#define F_CPU 1000000UL

#if !defined(__AVR_ATmega328P__) && !defined(__AVR_ATmega328PA__)
#define __AVR_ATmega328P__ 1
#endif

#include <avr/io.h>
#include <stdint.h>

#define BAUD 9600UL
#define UBRR_VAL ((F_CPU + BAUD * 4UL) / (BAUD * 8UL) - 1UL)

static void usart0_init(void)
{
	UBRR0 = (uint8_t)UBRR_VAL;
	UCSR0A = (uint8_t)(1 << U2X0);
	UCSR0B = (uint8_t)((1 << RXEN0) | (1 << TXEN0));
	UCSR0C = (uint8_t)((1 << UCSZ01) | (1 << UCSZ00));
}

static void usart_tx(uint8_t b)
{
	while (!(UCSR0A & (uint8_t)(1 << UDRE0)))
		;
	UDR0 = b;
}

static uint8_t usart_rx(void)
{
	while (!(UCSR0A & (uint8_t)(1 << RXC0)))
		;
	return UDR0;
}

static void write_leds_byte(uint8_t v)
{
	/* PC5←bit7 … PC0←bit2; PD2←bit1; PD3←bit0 */
	PORTC = (PORTC & (uint8_t)0xC0) | (uint8_t)((v >> 2) & (uint8_t)0x3F);
	PORTD = (PORTD & (uint8_t)~((1 << PD2) | (1 << PD3)))
		| (uint8_t)(((v >> 1) & 1) << PD2)
		| (uint8_t)((v & 1) << PD3);
}

int main(void)
{
	PRR = 0x00;

	DDRC = (uint8_t)0x3F; /* PC0–PC5 outputs */
	DDRD = (uint8_t)((1 << DDD1) | (1 << DDD2) | (1 << DDD3)); /* TX, PD2 PD3 */
	PORTC = (uint8_t)0x3F; /* LEDs off (active low) */
	PORTD = (uint8_t)((1 << PD0) | (1 << PD1) | (1 << PD2) | (1 << PD3));

	usart0_init();

	for (uint8_t i = 0; i < 3; i++)
	{
		uint8_t b = usart_rx();
		write_leds_byte(b);
		usart_tx((uint8_t)(b + 1U));
	}

	for (;;)
		;

	return 0;
}
