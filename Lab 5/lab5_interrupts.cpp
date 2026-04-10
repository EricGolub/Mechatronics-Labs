/*
 * lab5_interrupts.cpp
 * Lab 5 part 3 - INT0/INT1 on PD2/PD3, chase PC0-PC5, LED6 PB0 LED7 PB1
 */

#define FREQ_CLK 1000000

#include <avr/io.h>
#include <avr/interrupt.h>

#define CHASE_ON_MS   200
#define CHASE_OFF_MS  200
#define LED7_HOLD_MS  3000

volatile unsigned char chase_led_lit = 0xFF;
volatile unsigned char narrow_mode = 0;
volatile unsigned char led6_ok = 0;
volatile unsigned char switch0_done = 0;
volatile unsigned char switch1_done = 0;
volatile unsigned char led7_pending = 0;

void wait(volatile int multiple);
void show_chase(unsigned char led);
void next_led(unsigned char *pos);
void do_led7_hold(unsigned char *pos);

int main(void)
{
	unsigned char pos = 0;

	DDRC = 0b00111111;
	DDRB = 0b00000011;
	DDRD = 0b00000000;

	PORTC = 0b00111111;
	PORTB = 0b00000011;
	PORTD = 0b00001100;

	EICRA = 1<<ISC01 | 0<<ISC00 | 1<<ISC11 | 0<<ISC10;
	EIMSK = 1<<INT1 | 1<<INT0;
	sei();

	while(1)
	{
		if (led7_pending)
			do_led7_hold(&pos);

		show_chase(pos);
		wait(CHASE_ON_MS);

		show_chase(0xFF);
		wait(CHASE_OFF_MS);

		next_led(&pos);
	}

	return 0;
}

ISR(INT0_vect)
{
	if (switch0_done)
		return;
	if (chase_led_lit != 2)
		return;

	PORTB = PORTB & 0b11111110;
	switch0_done = 1;
	led6_ok = 1;
	narrow_mode = 1;
}

ISR(INT1_vect)
{
	if (!led6_ok || switch1_done)
		return;
	if (chase_led_lit != 5)
		return;

	PORTB = PORTB & 0b11111101;
	switch1_done = 1;
	led7_pending = 1;
}

void show_chase(unsigned char led)
{
	PORTC = 0b00111111;
	if (led != 0xFF)
		PORTC = PORTC & ~(1 << led);
	chase_led_lit = led;
}

void next_led(unsigned char *pos)
{
	if (narrow_mode)
	{
		if (*pos < 3)
			*pos = 3;
		else if (*pos >= 5)
			*pos = 3;
		else
			(*pos)++;
	}
	else
	{
		if (*pos >= 5)
			*pos = 0;
		else
			(*pos)++;
	}
}

void do_led7_hold(unsigned char *pos)
{
	cli();
	led7_pending = 0;
	sei();

	PORTC = 0b00111111;
	wait(LED7_HOLD_MS);
	PORTB = PORTB | 0b00000011;

	narrow_mode = 0;
	led6_ok = 0;
	switch0_done = 0;
	switch1_done = 0;
	*pos = 0;
	show_chase(0xFF);
}

void wait(volatile int number_of_msec) {
	char register_B_setting;
	char count_limit;

	switch(FREQ_CLK) {
		case 16000000:
		register_B_setting = 0b00000011;
		count_limit = 250;
		break;
		case 8000000:
		register_B_setting =  0b00000011;
		count_limit = 125;
		break;
		case 1000000:
		register_B_setting = 0b00000010;
		count_limit = 125;
		break;
	}

	while (number_of_msec > 0) {
		TCCR0A = 0x00;
		TCNT0 = 0;
		TCCR0B =  register_B_setting;
		while (TCNT0 < count_limit);
		TCCR0B = 0x00;
		number_of_msec--;
	}
}
