/*
 * lab4_timing_delays.cpp — MEMS 1049 Lab 4 (timing / delays)
 * Lab 1 wiring: PD3 switch, PD6 & PD7 LEDs (active low, both same pattern).
 * Fuses: 1 MHz CPU (8 MHz / 8) per lab handout. Delays via Timer0, not _delay_ms.
 *
 * Pattern: A-C-B-C-A-C-A-D-A-D-B-C-B-C-A-D-B-C-B-C-B
 *   A = short on 200 ms, B = long on 600 ms, C = short off 200 ms, D = long off 600 ms.
 * Wait for PD3 “pressed” (same sense as Lab 1 main: PIND & bit3) to start; pause at
 * each phase boundary if switch held until release; after pattern, 2 s off, repeat.
 */

#undef F_CPU
#define F_CPU 1000000UL

#if !defined(__AVR_ATmega328P__) && !defined(__AVR_ATmega328PA__)
#define __AVR_ATmega328P__ 1
#endif

#include <avr/io.h>
#include <stdint.h>

#define SW1_MASK 0b00001000 /* PD3 — use PD4 (0b00010000) instead if you wired that switch */

#define LED_MASK ((1 << PD6) | (1 << PD7))

static void leds_both_off(void)
{
	PORTD |= (uint8_t)LED_MASK;
}

static void leds_both_on(void)
{
	PORTD &= (uint8_t)~LED_MASK;
}

static uint8_t switch_pressed(void)
{
	return (uint8_t)((PIND & SW1_MASK) != 0);
}

/* Timer0 ~1 ms per outer iteration at F_CPU 1 MHz (same idea as course delay examples). */
static void wait_ms(uint16_t ms)
{
	while (ms > 0U)
	{
		TCCR0A = 0x00;
		TCNT0 = 0;
		TCCR0B = 0b00000010; /* clk/8 */
		while (TCNT0 < 125);
		TCCR0B = 0x00;
		ms--;
	}
}

static void phase_from_char(char c, uint16_t *ms_out, uint8_t *on_out)
{
	switch (c)
	{
	case 'A':
		*ms_out = 200U;
		*on_out = 1U;
		break;
	case 'B':
		*ms_out = 600U;
		*on_out = 1U;
		break;
	case 'C':
		*ms_out = 200U;
		*on_out = 0U;
		break;
	case 'D':
		*ms_out = 600U;
		*on_out = 0U;
		break;
	default:
		*ms_out = 0U;
		*on_out = 0U;
		break;
	}
}

static void run_pattern(void)
{
	static const char seq[] = "ACBCACADADBCBCADBCBCB";
	uint8_t i;

	for (i = 0; i < (uint8_t)(sizeof(seq) - 1U); i++)
	{
		uint16_t ms;
		uint8_t on;

		phase_from_char(seq[i], &ms, &on);
		if (on)
			leds_both_on();
		else
			leds_both_off();

		wait_ms(ms);
		while (switch_pressed());
	}
}

int main(void)
{
	DDRD = 0b11000000;
	/* LEDs off; pull-ups on PD3/PD4 so either Lab 1 switch reads defined when open */
	PORTD = 0b11011000;

	for (;;)
	{
		while (!switch_pressed())
			leds_both_off();

		run_pattern();

		leds_both_off();
		wait_ms(2000U);
		while (switch_pressed())
			;
	}
}
