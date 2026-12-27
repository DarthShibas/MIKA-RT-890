/* MIKA for the Radtel RT-890. Copyright 2026 The MIKA Project. Apache License 2.0, see LICENSE. */
// Update mode with PTT, as on all MIKA and KITSUNE radios: hold PTT and switch on. It understands what the maker's loader
// does (both side keys), so the same program works with both, and it never touches that loader: if an update breaks off,
// both side keys still work.
#include <at32f421.h>
#include "app/update.h"
#include "driver/delay.h"
#include "driver/pins.h"
#include "misc.h"
#include "helper/helper.h"
#include "ui/helper.h"

#define APP	0x08001400U	// the loader is below it
#define SIZE	60416U
#define PAGE	1024U
#define FLASH_BUSY	1U
#define FLASH_PROGRAM	1U
#define FLASH_ERASE	2U
#define FLASH_START	0x40U
#define FLASH_LOCK	0x80U

// In RAM, because the program it is part of is erased. It calls nothing and no interrupt runs.
// The lamp is on while it waits and flashes while it writes
__attribute__((section(".data.update"), noinline, noreturn)) static void Run(void)
{
	static uint8_t b[132];
	uint32_t n = 0, quiet = 0, blocks = 0, i;
	bool bErased = false;

	for (;;) {
		if (!(USART1->sts & USART_RDBF_FLAG)) {
			quiet++;
			if (quiet == 3000000U) {	// a packet that never ends
				n = 0;
			}
			if (quiet == 900000000U && !bErased) {	// some minutes, and nobody came
				break;
			}
			continue;
		}
		quiet = 0;
		b[n++] = USART1->dt;
		const uint32_t Want = b[0] == 0x57 ? 132 : b[0] == 0x39 ? 5 : b[0] == 0x52 ? 4 : 0;
		if (n < Want) {
			continue;
		}
		n = 0;
		if (!Want) {
			continue;
		}

		uint8_t Sum = 0, Reply = 0xFF;	// also what a read gets: so the program knows this mode

		for (i = 0; i < Want - 1; i++) {
			Sum += b[i];
		}
		if (Sum == b[i] && Want != 4) {
			Reply = 0x06;
			FLASH->unlock = 0x45670123U;
			FLASH->unlock = 0xCDEF89ABU;
			if (Want == 5) {
				if (b[3] == 0x55) {
					for (i = 0; i < SIZE; i += PAGE) {
						FLASH->ctrl = FLASH_ERASE;
						FLASH->addr = APP + i;
						FLASH->ctrl = FLASH_ERASE | FLASH_START;
						while (FLASH->sts & FLASH_BUSY) {
						}
						if (!(i & 0x0C00)) {
							GPIOA->odt ^= BOARD_GPIOA_LED_GREEN;
						}
					}
					bErased = true;
				}
			} else {
				const uint32_t At = b[1] << 8 | b[2];

				if (!bErased || At > SIZE - 128 || At & 127) {
					Reply = 0xFF;
				} else {
					FLASH->ctrl = FLASH_PROGRAM;
					for (i = 0; i < 128; i += 2) {
						const uint16_t Half = b[3 + i] | b[4 + i] << 8;

						*(volatile uint16_t *)(APP + At + i) = Half;
						while (FLASH->sts & FLASH_BUSY) {
						}
						if (*(volatile uint16_t *)(APP + At + i) != Half) {
							Reply = 0xFF;
						}
					}
					if (!(++blocks & 15)) {
						GPIOA->odt ^= BOARD_GPIOA_LED_GREEN;
					}
				}
			}
			FLASH->ctrl = FLASH_LOCK;
			quiet = 0;
		}
		USART1->dt = Reply;
		while (!(USART1->sts & USART_TDC_FLAG)) {
		}
		if (blocks == SIZE / 128) {
			break;
		}
	}
	SCB->AIRCR = 0x05FA0004U;
	for (;;) {
	}
}

void UPDATE_Check(void)
{
	uint8_t i;

	// The wire of PTT is the cable's too, where a low is never longer than a byte
	for (i = 0; i < 100; i++) {
		if (gpio_input_data_bit_read(GPIOB, BOARD_GPIOB_KEY_PTT)) {
			return;
		}
		DELAY_WaitMS(1);
	}
	SCREEN_TurnOn();
	UI_DrawString(36, 56, "UPDATE MODE", 11);
	gpio_bits_set(GPIOA, BOARD_GPIOA_LED_GREEN);
	__disable_irq();
	Run();
}
