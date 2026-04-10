/*
 * Lab 5 — Part 3 (Interrupts)
 * MEMS 1049
 *
 * Circuit (see Lab5-Interrupts.pdf):
 *   LEDs 0–5 (active low): PC0–PC5
 *   Switch 0: PD2 (INT0), nominal high, low when closed — falling edge
 *   Switch 1: PD3 (INT1), same
 *   LED 6, 7 (active low): PB0, PB1
 *
 * Behavior:
 *   Main: one LED at a time chases PC0→…→PC5 with equal on/off dwell times.
 *   INT0: if switch 0 pressed while LED 2 is on → LED 6 on, stay on; chase only PC3–PC5.
 *         Other INT0 presses ignored until full pattern restarts.
 *   INT1: only after LED 6 was successfully turned on; if switch 1 pressed while LED 5 is on
 *         → LED 7 on 3 s, then all LEDs off and full chase restarts.
 */

/*
 * F_CPU — must match the ATmega328P system clock (ICLK), or _delay_ms is wrong.
 *
 * You measured ~3300 ms per chase “on” step while CHASE_ON_MS is 200 → ratio ~16.5.
 * That matches a build that assumed 16 MHz (F_CPU=16000000) on a chip actually running
 * ~1 MHz — common with default fuses: internal 8 MHz RC + CKDIV8 (÷8).
 *
 * This file sets F_CPU to 1 MHz and overrides any toolchain -DF_CPU so delays match hardware.
 * If you later use a 16 MHz crystal and clear CKDIV8, change to 16000000UL (or 8000000UL, etc.).
 */
#undef F_CPU
#define F_CPU 1000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

/* Dwell time per phase (ms); equal on and off — adjust for reaction comfort / clue box timing. */
#define CHASE_ON_MS  200
#define CHASE_OFF_MS 200
#define LED7_HOLD_MS 3000U

/* Which chase LED (0–5) is driven on during the on-phase; 0xFF = off-phase (none lit). */
volatile uint8_t g_chase_led_lit = 0xFF;

volatile uint8_t g_narrow_scroll = 0;   /* 1 → chase only PC3, PC4, PC5 */
volatile uint8_t g_led6_success  = 0;   /* INT0 succeeded; enables INT1 */
volatile uint8_t g_switch0_used  = 0;   /* lock INT0 until reset */
volatile uint8_t g_switch1_used  = 0;   /* lock INT1 until reset */
volatile uint8_t g_led7_pending  = 0;   /* main runs 3 s hold and full reset */

ISR(INT0_vect)
{
	if (g_switch0_used)
		return;
	if (g_chase_led_lit != 2)
		return;

	PORTB &= ~(1 << PORTB0); /* LED 6 on (active low) */
	g_switch0_used = 1;
	g_led6_success = 1;
	g_narrow_scroll = 1;
}

ISR(INT1_vect)
{
	if (!g_led6_success || g_switch1_used)
		return;
	if (g_chase_led_lit != 5)
		return;

	PORTB &= ~(1 << PORTB1); /* LED 7 on (active low) */
	g_switch1_used = 1;
	g_led7_pending = 1;
}

static void chase_show(uint8_t index0_to_5_or_ff)
{
	PORTC = 0x3F; /* all chase LEDs off (active low) */
	if (index0_to_5_or_ff != 0xFF)
		PORTC &= ~(1 << index0_to_5_or_ff);
	g_chase_led_lit = index0_to_5_or_ff;
}

/* Many ms in one _delay_ms() can misbehave at some F_CPU/avr-libc combos; 1 ms steps are reliable. */
static void delay_ms_accum(uint16_t ms)
{
	while (ms--)
		_delay_ms(1);
}

static void advance_pos(uint8_t *pos)
{
	if (g_narrow_scroll)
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

static void handle_led7_sequence(uint8_t *pos)
{
	cli();
	g_led7_pending = 0;
	sei();

	/* Chase LEDs off. LED 6 and 7 both stay on for the hold (ISR lit LED 7; LED 6 still on). */
	PORTC = 0x3F;
	delay_ms_accum(LED7_HOLD_MS);
	PORTB |= (1 << PORTB0) | (1 << PORTB1); /* both active-low LEDs off */

	g_narrow_scroll = 0;
	g_led6_success = 0;
	g_switch0_used = 0;
	g_switch1_used = 0;
	*pos = 0;
	chase_show(0xFF);
}

int main(void)
{
	DDRC = 0x3F;              /* PC0–PC5 outputs */
	DDRB |= (1 << DDB0) | (1 << DDB1); /* PB0, PB1 outputs */
	DDRD &= ~((1 << DDD2) | (1 << DDD3)); /* PD2, PD3 input */

	PORTC = 0x3F;            /* chase LEDs off */
	PORTB |= (1 << PORTB0) | (1 << PORTB1); /* LED 6,7 off */
	PORTD |= (1 << PORTD2) | (1 << PORTD3); /* pull-ups on switches */

	/* INT0, INT1: falling edge */
	EICRA = (1 << ISC01) | (0 << ISC00) | (1 << ISC11) | (0 << ISC10);
	EIMSK = (1 << INT0) | (1 << INT1);

	uint8_t pos = 0;

	sei();

	for (;;)
	{
		if (g_led7_pending)
			handle_led7_sequence(&pos);

		chase_show(pos);
		_delay_ms(CHASE_ON_MS);

		chase_show(0xFF);
		_delay_ms(CHASE_OFF_MS);

		advance_pos(&pos);
	}

	return 0;
}
