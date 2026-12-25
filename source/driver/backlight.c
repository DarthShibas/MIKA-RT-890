/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
#include "driver/backlight.h"
#include "driver/pins.h"

// The backlight's pin has no timer of its own, so a timer interrupt switches it: 20000 short pulses a second, which is
// too fast to see and to hear. It runs only while the screen is dimmed
static volatile uint16_t Width;

void HandlerTMR14_GLOBAL(void)
{
	uint16_t i;

	TMR14->ists = 0;
	GPIOA->scr = BOARD_GPIOA_LCD_RESX;
	for (i = Width; i; i--) {
		__NOP();
	}
	GPIOA->clr = BOARD_GPIOA_LCD_RESX;
}

void BACKLIGHT_Set(uint8_t Level)
{
	static const uint8_t Widths[BACKLIGHT_FULL] = { 0, 12, 36, 84, 180 };

	NVIC_DisableIRQ(TMR14_GLOBAL_IRQn);
	TMR14->ctrl1 = 0;
	TMR14->ists = 0;
	NVIC_ClearPendingIRQ(TMR14_GLOBAL_IRQn);

	if (Level == BACKLIGHT_OFF || Level >= BACKLIGHT_FULL) {
		if (Level) {
			GPIOA->scr = BOARD_GPIOA_LCD_RESX;
		} else {
			GPIOA->clr = BOARD_GPIOA_LCD_RESX;
		}
		return;
	}
	Width = Widths[Level];
	crm_periph_clock_enable(CRM_TMR14_PERIPH_CLOCK, TRUE);
	TMR14->div = 0;
	TMR14->pr = 3599;	// 72 MHz / 3600
	TMR14->cval = 0;
	TMR14->iden = TMR_OVF_INT;
	NVIC_SetPriority(TMR14_GLOBAL_IRQn, 0);	// nothing makes a pulse longer
	NVIC_EnableIRQ(TMR14_GLOBAL_IRQn);
	TMR14->ctrl1 = 1;
}
