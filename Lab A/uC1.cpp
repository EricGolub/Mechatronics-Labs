/*
 * uC1.cpp — MEMS 1049 Lab A (async serial)
 * PD1 TXD → µC2 PD0 RXD ; PD0 RXD ← µC2 PD1 TXD ; GND common.
 * PD3 = OC2B, Timer2 fast PWM inverting, active-low LED + 220 Ω to Vcc.
 *
 * F_CPU must match the chip. At 1 MHz, USART uses double speed (U2X) for 9600 baud.
 * Pair with uC2.cpp (identical baud / frame format).
 */

#undef F_CPU
#define F_CPU 1000000UL

#if !defined(__AVR_ATmega328P__) && !defined(__AVR_ATmega328PA__)
#define __AVR_ATmega328P__ 1
#endif

#include <avr/io.h>
#include <stdint.h>
#include <util/delay.h>

#define BAUD 9600UL
#define UBRR_VAL ((F_CPU + BAUD * 4UL) / (BAUD * 8UL) - 1UL) /* U2X */

static void usart0_init(void)
{
	UBRR0 = (uint8_t)UBRR_VAL;
	UCSR0A = (uint8_t)(1 << U2X0);
	UCSR0B = (uint8_t)((1 << RXEN0) | (1 << TXEN0));
	UCSR0C = (uint8_t)((1 << UCSZ01) | (1 << UCSZ00)); /* 8N1 */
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

/* Timer2 fast PWM on OC2B, inverting: OCR2B 0x00 = LED off, 0xFF = brightest (lab handout). */
static void timer2_pwm_oc2b_inverting_init(void)
{
	/* Fast PWM TOP=0xFF; COM2B1:0 = 11 → set OC2B on compare match, clear at BOTTOM (inverting) */
	TCCR2A = (uint8_t)((1 << COM2B1) | (1 << COM2B0) | (1 << WGM21) | (1 << WGM20));
	TCCR2B = (uint8_t)((1 << CS22)); /* clk/64 */
	OCR2B = 0x00;
}

int main(void)
{
	PRR = 0x00;

	DDRD = (uint8_t)((1 << DDD1) | (1 << DDD3)); /* TX, OC2B */
	PORTD = (uint8_t)(1 << PD0); /* RX pull-up */

	usart0_init();
	timer2_pwm_oc2b_inverting_init();

	_delay_ms(1000);

	usart_tx(0xFE);
	OCR2B = usart_rx();
	_delay_ms(3000);

	usart_tx(0xFF);
	OCR2B = usart_rx();
	_delay_ms(3000);

	usart_tx(0x55);
	OCR2B = usart_rx();

	for (;;)
		;

	return 0;
}
