/*
 * Copyright (c) Custom Copyright. 2019-2020. All rights reserved.
 *
 * If distributed as part of the Linux kernel, the following license terms
 * apply:
 *
 * * This program is free software; you can redistribute it and/or modify
 * * it under the terms of the GNU General Public License version 2 and
 * * only version 2 as published by the Free Software Foundation.
 * *
 * * This program is distributed in the hope that it will be useful,
 * * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * * GNU General Public License for more details.
 *
 * Otherwise, the following license terms apply:
 *
 * * Redistribution and use in source and binary forms, with or without
 * * modification, are permitted provided that the following conditions
 * * are met:
 * * 1) Redistributions of source code must retain the above copyright
 * *    notice, this list of conditions and the following disclaimer.
 * * 2) Redistributions in binary form must reproduce the above copyright
 * *    notice, this list of conditions and the following disclaimer in the
 * *    documentation and/or other materials provided with the distribution.
 * * 3) Neither the name of Custom Copyright nor the names of its contributors may
 * *    be used to endorse or promote products derived from this software
 * *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef __WIRELESS_CHARGE_H__
#define __WIRELESS_CHARGE_H__

#include "charge.h"

enum power_type {
    POWER_0W,
    POWER_2P5W,
    POWER_5W,
    POWER_7P5W,
    POWER_10W,
    POWER_15W
};

#ifdef MBB_CHG_RT3181C
void rt3181c_init(void);
void rt3181c_late_init(void);
#else
static inline void rt3181c_init(void)
{
}
static inline void rt3181c_late_init(void)
{
}
#endif

#ifdef MBB_CHG_WIRELESS
struct wireless_chip {
    const char name[CHG_CHIP_NAME_SIZE];
    u8 address;
    u8 ext_clk;
    struct list_head entry;
    s32 (*probe)(struct wireless_chip *chip);
};

s32 wireless_chip_register(struct wireless_chip *chip);
void chg_wireless_init(void);
void chg_wireless_late_init(void);
void chg_wireless_chip_init(void);
#else
struct wireless_chip {
    const char name[CHG_CHIP_NAME_SIZE];
};

static inline s32 wireless_chip_register(struct wireless_chip *chip)
{
    return -1;
}
static inline void chg_wireless_init(void)
{
    return;
}
static inline void chg_wireless_late_init(void)
{
    return;
}

static inline void chg_wireless_chip_init(void)
{
    return;
}
#endif
#endif

