/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2025 Junior Coder Rescue Team
 * (junior.coder.rescue.team@gmail.com)
 *
 * See the LICENSE file in the project root for more details.
 */

#include "dev_keypad.h"

#include "bsp_keypad.h"
#include "common_keypad.h"

#ifdef UNIT_TEST
#include <stdio.h>
#define dev_printf printf
#else
#include "dev_uart.h"
#endif

#define DEBOUNCE_MS 50

static void _mcp_write(uint8_t reg, uint8_t val);
static uint8_t _mcp_read(uint8_t reg);

int dev_keypad_init(keypad_ctx_t *ctx)
{
    ctx->last_key = KEYPAD_NONE;

    bsp_spi_init();

    _mcp_write(MCP_REG_IODIRA, 0xF0);
    _mcp_write(MCP_REG_IODIRB, 0x0F);
    _mcp_write(MCP_REG_GPPUB, 0x0F);

    return 0;
}

int dev_keypad_read_key(keypad_ctx_t *ctx)
{
    static uint32_t last_time = 0;
    for (int row = 0; row < 4; row++)
    {
        uint8_t row_val = ~(1 << row) & 0x0F;
        _mcp_write(MCP_REG_GPIOA, row_val);
        bsp_spi_delay(1);

        uint8_t col = _mcp_read(MCP_REG_GPIOB) & 0x0F;
        if (col != 0x0F)
        {
            uint8_t pressed = (~col) & 0x0F;
            for (int i = 0; i < 4; i++)
            {
                if (pressed & (1 << i))
                {
                    int key = row * 4 + i;
                    uint32_t now = bsp_spi_get_tick();
                    if (key != ctx->last_key && (now - last_time) > DEBOUNCE_MS)
                    {
                        ctx->last_key = key;
                        last_time = now;
                        return key;
                    }
                }
            }
        }
    }

    return -1;
}

void dev_keypad_print_key(int key)
{
    if (key < 0)
        return;

    dev_printf("KEY: %d\n\r", key);
}

static void _mcp_write(uint8_t reg, uint8_t val)
{
    uint8_t tx[3] = {MCP_OPCODE_WRITE, reg, val};
    uint8_t rx[3];

    bsp_spi_transceive(tx, rx, 3);
}

static uint8_t _mcp_read(uint8_t reg)
{
    uint8_t tx[3] = {MCP_OPCODE_READ, reg, 0xFF};
    uint8_t rx[3];

    bsp_spi_transceive(tx, rx, 3);

    return rx[2];
}
