/*
 * lab8_stepper.cpp
 * Lab 8 part 3 - Enables PD6, PD7 (high). M1: PD0 Fwd, PD1 Rev. M2: PD4 Fwd, PD5 Rev.
 * MEMS wave: 1a->PD0, 1b->PD1, 2a->PD4, 2b->PD5. Switch PD2, LEDs PB0/PB1.
 */

#define FREQ_CLK 1000000

#include <avr/io.h>
#include <stdint.h>

#define STEPS_PER_REV 48 /* 7.5 deg/step full step -> 360/7.5 */

volatile int phase_step = 1;

void step_CW(void);
void step_CCW(void);
void wait(volatile int multiple);

/* MEMS bits 7..4 = 1a,1b,2a,2b -> PD0, PD1, PD4, PD5; PD6 PD7 always high (enables). */
static void portd_set_pattern(uint8_t mems_pat)
{
	uint8_t p = 0;
	if (mems_pat & 0x80)
		p |= (1 << PD0);
	if (mems_pat & 0x40)
		p |= (1 << PD1);
	if (mems_pat & 0x20)
		p |= (1 << PD4);
	if (mems_pat & 0x10)
		p |= (1 << PD5);
	PORTD = (PORTD & (uint8_t)~((1 << PD0) | (1 << PD1) | (1 << PD4) | (1 << PD5))) | p
		| (1 << PD6) | (1 << PD7) | (1 << PD2);
}

static void leds_off(void)
{
	PORTB |= (1 << PB0) | (1 << PB1);
}

static void led_forward(void)
{
	PORTB &= ~(1 << PB0);
	PORTB |= (1 << PB1);
}

static void led_backward(void)
{
	PORTB |= (1 << PB0);
	PORTB &= ~(1 << PB1);
}

static void move_cw(uint16_t steps, uint16_t total_ms)
{
	uint16_t per = total_ms / steps;
	if (per < 1)
		per = 1;
	uint32_t elapsed = 0;
	for (uint16_t i = 0; i < steps; i++)
	{
		led_forward();
		step_CW();
		wait((volatile int)per);
		elapsed += per;
	}
	if (elapsed < total_ms)
		wait((volatile int)(total_ms - elapsed));
	leds_off();
}

static void move_ccw(uint16_t steps, uint16_t total_ms)
{
	uint16_t per = total_ms / steps;
	if (per < 1)
		per = 1;
	uint32_t elapsed = 0;
	for (uint16_t i = 0; i < steps; i++)
	{
		led_backward();
		step_CCW();
		wait((volatile int)per);
		elapsed += per;
	}
	if (elapsed < total_ms)
		wait((volatile int)(total_ms - elapsed));
	leds_off();
}

int main(void)
{
	DDRB |= (1 << DDB0) | (1 << DDB1);
	DDRD = (1 << DDD0) | (1 << DDD1) | (1 << DDD4) | (1 << DDD5) | (1 << DDD6) | (1 << DDD7);
	PORTB |= (1 << PB0) | (1 << PB1);
	PORTD = (1 << PD2) | (1 << PD6) | (1 << PD7);

	while (1)
	{
		while (PIND & (1 << PD2))
			;
		wait(20);

		move_cw((uint16_t)(180UL * STEPS_PER_REV / 360UL), 2000);
		wait(500);

		move_ccw((uint16_t)(90UL * STEPS_PER_REV / 360UL), 1000);
		wait(500);

		move_cw((uint16_t)(270UL * STEPS_PER_REV / 360UL), 2000);

		while (!(PIND & (1 << PD2)))
			;
		while (PIND & (1 << PD2))
			;
	}

	return 0;
}

void step_CCW(void)
{
	switch (phase_step)
	{
	case 1:
		portd_set_pattern(0b00010000);
		phase_step = 2;
		break;
	case 2:
		portd_set_pattern(0b01000000);
		phase_step = 3;
		break;
	case 3:
		portd_set_pattern(0b00100000);
		phase_step = 4;
		break;
	case 4:
		portd_set_pattern(0b10000000);
		phase_step = 1;
		break;
	}
}

void step_CW(void)
{
	switch (phase_step)
	{
	case 1:
		portd_set_pattern(0b00100000);
		phase_step = 4;
		break;
	case 2:
		portd_set_pattern(0b10000000);
		phase_step = 1;
		break;
	case 3:
		portd_set_pattern(0b00010000);
		phase_step = 2;
		break;
	case 4:
		portd_set_pattern(0b01000000);
		phase_step = 3;
		break;
	}
}

void wait(volatile int number_of_msec)
{
	char register_B_setting;
	char count_limit;

	switch (FREQ_CLK)
	{
	case 16000000:
		register_B_setting = 0b00000011;
		count_limit = 250;
		break;
	case 8000000:
		register_B_setting = 0b00000011;
		count_limit = 125;
		break;
	case 1000000:
		register_B_setting = 0b00000010;
		count_limit = 125;
		break;
	}

	while (number_of_msec > 0)
	{
		TCCR0A = 0x00;
		TCNT0 = 0;
		TCCR0B = register_B_setting;
		while (TCNT0 < count_limit)
			;
		TCCR0B = 0x00;
		number_of_msec--;
	}
}
