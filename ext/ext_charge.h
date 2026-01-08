/*
 * Copyright (c) TD Tech Ltd. 2019-2020. All rights reserved.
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
 * * 3) Neither the name of Huawei nor the names of its contributors may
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

#ifndef __EXT_CHARGE_H__
#define __EXT_CHARGE_H__

#include "charge.h"

struct ext_operations {
	bool (*open_default_chg)(void);
	bool (*open_min_chg)(void);
	s32 (*set_wireless_out_en)(bool enable);
	s32 (*set_usb_c_out_en)(bool enable);
	s32 (*set_usb_a_out_en)(bool enable);
	bool (*is_port_a_attach)(void);
	bool (*is_port_c_attach)(void);
	bool (*clr_irq)(void);
};

#ifdef MBB_CHG_EXTCHG
struct ext_chip {
	const char name[CHG_CHIP_NAME_SIZE];
	u8 address;
	struct list_head entry;
	s32 (*probe)(struct ext_chip *);
	struct ext_operations *operations;
};

s32 ext_chip_register(struct ext_chip *chip);
bool ext_is_port_a_attach_device(void);
bool ext_is_port_c_attach_device(void);
bool ext_is_port_a_c_both_attach(void);
bool ext_start_self_connection(void);
bool ext_is_self_connection(void);
bool ext_is_port_c_ext_charge(void);
s32 ext_set_wireless_out_en(bool enable);
bool ext_clr_irq(void);
void chg_extchg_init(void);
#else
struct ext_chip {
	const char name[CHG_CHIP_NAME_SIZE];
};

static inline s32 ext_chip_register(struct ext_chip *chip)
{
	return -1;
}

static inline bool ext_is_port_a_attach_device(void)
{
	return false;
}

static inline bool ext_is_port_c_attach_device(void)
{
	return false;
}

static inline bool ext_is_port_a_c_both_attach(void)
{
	return false;
}

static inline bool ext_start_self_connection(void)
{
	return false;
}

static inline bool ext_is_self_connection(void)
{
	return false;
}

static inline bool ext_is_port_c_ext_charge(void)
{
	return false;
}

static inline s32 ext_set_wireless_out_en(bool enable)
{
	return -1;
}

static inline bool ext_clr_irq(void)
{
	return false;
}

static inline void chg_extchg_init(void)
{
	return;
}
#endif
#ifdef MBB_CHG_RT7885
s32 rt7885_init(void);
#else
static inline s32 rt7885_init(void)
{
	return 0;
}
#endif
#endif
