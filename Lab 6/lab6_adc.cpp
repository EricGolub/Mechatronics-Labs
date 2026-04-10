/*
 * lab6_adc.cpp
 * Lab 6 part 3 - pot on PC5, LEDs PC0-PC4 active low, AVCC to 5V
 */

#include <avr/io.h>

unsigned char sensorvalue = 0;

int main(void)
{
	DDRC = 0b00011111;
	PORTC = 0b00111111;

	PRR = 0x00;
	ADCSRA = 0b10000111;
	ADMUX = 0b01100101;  /* AVcc, ADLAR, channel ADC5 */

	DIDR0 = 1 << ADC5D;

	while(1)
	{
		ADCSRA = ADCSRA | 0b01000000;
		while ((ADCSRA & 0b00010000) == 0);

		sensorvalue = ADCH;

		if (sensorvalue <= 51)
			PORTC = 0b00111110;
		else if (sensorvalue <= 102)
			PORTC = 0b00111101;
		else if (sensorvalue <= 153)
			PORTC = 0b00111011;
		else if (sensorvalue <= 204)
			PORTC = 0b00110111;
		else
			PORTC = 0b00101111;
	}

	return 0;
}
