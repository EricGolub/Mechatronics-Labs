/*
 * lab7_motor.cpp
 * Lab 7 part 3 - ADC PC5, LEDs PC0-4, PWM PD6 enable, PD0 fwd, PD1 rev (SN754410 M1)
 */

#include <avr/io.h>

/* Raise if the motor barely moves in the slow LED zones (friction); must stay below FAST_DUTY_MIN. */
uint8_t slow_duty_min_percent = 10;

#define FAST_DUTY_MIN_PERCENT  30U

int main(void)
{
	uint16_t adc;
	uint8_t duty_pct;

	DDRC = 0b00011111;
	DDRD = (1 << PD6) | (1 << PD0) | (1 << PD1);
	PORTC = 0b00111111;
	PORTD = 0;

	PRR = 0x00;
	ADCSRA = 0b10000111;
	ADMUX = (1 << REFS0) | 5;
	DIDR0 = 1 << ADC5D;

	OCR0A = 0;
	TCCR0A = (1 << COM0A1) | (1 << WGM01) | (1 << WGM00);
	TCCR0B = (1 << CS01) | (1 << CS00);

	while (1)
	{
		ADCSRA |= (1 << ADSC);
		while (ADCSRA & (1 << ADSC))
			;
		adc = ADC;

		if (adc <= 511u)
			duty_pct = (uint8_t)((50UL * (511u - adc)) / 511u);
		else
			duty_pct = (uint8_t)((50UL * (adc - 511u)) / 512u);

		if (duty_pct == 0)
			PORTD &= (uint8_t)~((1 << PD0) | (1 << PD1));
		else if (adc <= 511u)
			PORTD = (PORTD & (uint8_t)~((1 << PD0) | (1 << PD1))) | (1 << PD1);
		else
			PORTD = (PORTD & (uint8_t)~((1 << PD0) | (1 << PD1))) | (1 << PD0);

		OCR0A = (uint8_t)(((uint16_t)duty_pct * 128u) / 50u);

		if (duty_pct < slow_duty_min_percent)
			PORTC = 0b00111011;
		else if (adc <= 511u)
		{
			if (duty_pct >= FAST_DUTY_MIN_PERCENT)
				PORTC = 0b00111110;
			else
				PORTC = 0b00111101;
		}
		else
		{
			if (duty_pct >= FAST_DUTY_MIN_PERCENT)
				PORTC = 0b00101111;
			else
				PORTC = 0b00110111;
		}
	}

	return 0;
}
