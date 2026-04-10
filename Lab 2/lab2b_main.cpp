/*
 * lab2b_main.cpp — Lab 1 logic + Lab 2B counter (MEMS 1049)
 * PD3 / PD4 switches → PD6 / PD7 LEDs (active low), same as course Lab 1.
 * volatile count_switch1_presses: increments once per press (edge: released → pressed), not while held.
 */

#include <avr/io.h>

volatile unsigned char count_switch1_presses;

int main(void)
{
	unsigned char sw1_prev;

	count_switch1_presses = 0;
	sw1_prev = 0;

	DDRD = 0b11000000;
	PORTD = 0b11000000;

	while (1)
	{
		unsigned char sw1_now = (PIND & 0b00001000) != 0;

		if (sw1_now && !sw1_prev)
			count_switch1_presses++;

		sw1_prev = sw1_now;

		if (sw1_now)
		{
			PORTD = PORTD & 0b10111111;
		}
		else
		{
			PORTD = PORTD | 0b01000000;
		}

		if (PIND & 0b00010000)
		{
			PORTD = PORTD & 0b01111111;
		}
		else
		{
			PORTD = PORTD | 0b10000000;
		}
	}

	return 0;
}
