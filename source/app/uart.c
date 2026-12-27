/* Copyright 2023 Dual Tachyon
 * https://github.com/DualTachyon
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#include <string.h>
#include "app/uart.h"
#include "bsp/gpio.h"
#include "driver/pins.h"
#include "driver/serial-flash.h"
#include "driver/uart.h"
#include "radio/hardware.h"
#include "radio/scheduler.h"
#include "radio/settings.h"

#define IS_SHORT_CMD(c)		((c) == 0x52)
#define IS_DATA_CMD(c)		((c) >= 0x40 && (c) <= 0x4C)

static uint8_t Buffer[256];
static uint8_t BufferLength;
static uint8_t Region;
bool UART_IsFlashing;
volatile bool UART_IsPending;

volatile uint16_t UART_Timer;
volatile uint8_t UART_Gap;
volatile bool UART_IsRunning;

static uint8_t __attribute__((noinline)) CalcSum(const uint8_t *pBytes, uint8_t Size)
{
	uint8_t Sum = 0;
	uint8_t i;

	for (i = 0; i < Size; i++) {
		Sum += *pBytes++;
	}

	return Sum;
}


// Reads or writes a block. The main loop calls it: nothing else is at the flash memory then, and nothing holds up the interrupt
// which takes the bytes from the cable. Up to v3.9 the interrupt did this itself, bytes got lost while the main loop drew the
// PC LINK screen, and a write broke off
void __attribute__((noinline)) UART_Poll(void)
{
	// What the commands from 0x40 on write to: first page and number of pages, of 4 KB
	static const uint16_t Areas[13][2] = {
		{ 0x000, 0x2D0 }, { 0x2D0, 0x028 }, { 0x2F8, 0x022 }, { 0x31A, 0x002 }, { 0 }, { 0 }, { 0 },
		{ 0x3B5, 0x00A }, { 0x3BF, 0x001 }, { 0x3C1, 0x00A }, { 0 }, { 0x3D8, 0x00A }, { 0x31C, 0x099 },
	};
	const uint8_t Command = Buffer[0];
	uint16_t Count;
	uint16_t Page;
	uint16_t Block;
	uint16_t i;

	if (!UART_IsPending) {
		return;
	}
	Block = (Buffer[1] << 8) | Buffer[2];
	if (Command == 0x52) {
		SFLASH_Read(Buffer + 3, Block * 128, 128);
		Buffer[131] = CalcSum(Buffer, 0x83);
		UART_Timer = 1000;
		UART_IsPending = false;	// the next command comes after the last byte
		UART_Send(Buffer, 132);
		return;
	}
	gpio_bits_reset(GPIOB, BOARD_GPIOB_TX_BIAS_LDO);	// never on the air while writing,
	gStuckTimer = 0;					// so that there is nothing to rescue, see radio/scheduler.c
	// Why? Is this some left over from another radio?
	USART2->ctrl1_bit.uen = FALSE;

	Page = Areas[Command - 0x40][0];
	Count = Areas[Command - 0x40][1];
	if (Command == 0x48) {
		Region = 1;
	}

	UART_IsFlashing = true;

	if (Block == 0) {
		for (i = 0; i < Count; i++) {
			SFLASH_Erase(Page + i);
		}
	}

	SFLASH_Write(Buffer + 3, (Page * 4096U) + (Block * 128U), 128U);
	UART_Timer = 0xFFFF;	// a minute for the next one, then the radio starts again, see radio/scheduler.c
	UART_IsPending = false;
	UART_SendByte(0x06);
}

void HandlerUSART1(void)
{
	if (USART1->ctrl1_bit.rdbfien && USART1->sts & USART_RDBF_FLAG) {
		uint8_t Cmd;

		if (UART_IsPending) {
			(void)USART1->dt;
			return;
		}
		// A stray byte, from pressing PTT for example, isn't the beginning of the next command
		if (UART_Gap == 0) {
			BufferLength = 0;
		}
		UART_Gap = 200;
		Buffer[BufferLength++] = USART1->dt;

		BufferLength %= 256;
		Cmd = Buffer[0];
		if (BufferLength == 1 && Cmd != 0x35 && !IS_DATA_CMD(Cmd) && !IS_SHORT_CMD(Cmd)) {
			if (!UART_IsFlashing) {	// else it goes on
				UART_IsRunning = false;
				UART_Timer = 0;
			}
			UART_SendByte(0xFF);
			BufferLength = 0;
		} else {
			if ((Cmd == 0x35 && BufferLength == 5) || (IS_SHORT_CMD(Cmd) && BufferLength == 4) || (IS_DATA_CMD(Cmd) && BufferLength == 132)) {
				if (CalcSum(Buffer, BufferLength - 1) == Buffer[BufferLength - 1]) {
					static uint8_t Blocks;

					// The lamp flashes while a computer reads (green) or writes (red): a change every eighth of a second or so
					if (!(++Blocks & 7)) {
						gpio_bits_flip(GPIOA, IS_DATA_CMD(Cmd) ? BOARD_GPIOA_LED_RED : BOARD_GPIOA_LED_GREEN);
					}
					UART_IsRunning = true;
					UART_Timer = 1000;
					if (Cmd == 0x35) {
						if (Buffer[3] == 16) {
							UART_SendByte(0x06);
						} else if (Buffer[3] == 0xEE) {
							gpio_bits_reset(GPIOA, BOARD_GPIOA_LED_RED | BOARD_GPIOA_LED_GREEN);
							if (UART_IsFlashing) {
								if (Region == 1) {
									SETTINGS_BackupCalibration();
								}
								gpio_bits_set(GPIOA, BOARD_GPIOA_LED_GREEN);
								Region = 0;
								HARDWARE_Reboot();
							}
							UART_IsRunning = false;
							UART_Timer = 0;
						}
					} else {
						UART_IsPending = true;
					}
				} else {
					gpio_bits_reset(GPIOA, BOARD_GPIOA_LED_RED);
					UART_SendByte(0xFF);
				}
				BufferLength = 0;
			}
		}
	}
}

