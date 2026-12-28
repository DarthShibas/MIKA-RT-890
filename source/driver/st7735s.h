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

#ifndef DRIVER_ST7735S_H
#define DRIVER_ST7735S_H

#include <stdint.h>

enum ST7735S_Command_t {
	ST7735S_CMD_SLPOUT    = 0x11U,
	ST7735S_CMD_DISPON    = 0x29U,
	ST7735S_CMD_CASET     = 0x2AU,
	ST7735S_CMD_RASET     = 0x2BU,
	ST7735S_CMD_RAMWR     = 0x2CU,
	ST7735S_CMD_MADCTL    = 0x36U,
	ST7735S_CMD_IDMOFF    = 0x38U,
	ST7735S_CMD_IDMON     = 0x39U,
	ST7735S_CMD_COLMOD    = 0x3AU,
	ST7735S_CMD_FRMCTR1   = 0xB1U,
	ST7735S_CMD_FRMCTR2   = 0xB2U,
	ST7735S_CMD_FRMCTR3   = 0xB3U,
	ST7735S_CMD_INVCTR    = 0xB4U,
	ST7735S_CMD_PWCTR1    = 0xC0U,
	ST7735S_CMD_PWCTR2    = 0xC1U,
	ST7735S_CMD_PWCTR3    = 0xC2U,
	ST7735S_CMD_PWCTR4    = 0xC3U,
	ST7735S_CMD_PWCTR5    = 0xC4U,
	ST7735S_CMD_VMCTR1    = 0xC5U,
	ST7735S_CMD_GMCTRP1   = 0xE0U,
	ST7735S_CMD_GMCTRN1   = 0xE1U,
};

typedef enum ST7735S_Command_t ST7735S_Command_t;

void ST7735S_SendCommand(ST7735S_Command_t Command);
void ST7735S_SendData(uint8_t Data);
void ST7735S_SetPosition(uint8_t X, uint8_t Y);
void ST7735S_SendU16(uint16_t Data);
void ST7735S_Init(void);

#endif

