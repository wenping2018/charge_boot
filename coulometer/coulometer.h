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

#ifndef __COULOMETER_H__
#define __COULOMETER_H__

#include <mbb_chg.h>

#define CHG_COUL_NAME_SIZE 64

enum COULOMETER_TYPE {
	COULOMETER_TYPE_HI6421V700 = 0,
	COULOMETER_TYPE_HI6559V200 = 1
};

struct chg_coulometer {
	const char name[CHG_COUL_NAME_SIZE];
	struct coulometer_ops *operations;
};

struct coulometer_ops {
	u32 (*get_battery_voltage)(void);
	s32 (*get_battery_current)(void);
	s32 (*coul_reset)(void);
	void (*update_pmu_ocv)(int ocv);
	void (*battery_remove_handle)(void);
};

#ifdef MBB_CHG_COULOMETER
u32 coul_get_battery_voltage(void);
s32 coul_reset(void);
void coul_update_pmu_ocv(int32_t ocv);
void coul_battery_remove_handle(void);
s32 chg_coulometer_register(struct chg_coulometer *coul,
			    enum COULOMETER_TYPE coul_type);
s32 chg_coulometer_unregister(struct chg_coulometer *coul);
void chg_coul_initcall(void);
void chg_coul_late_initcall(void);
s32 hi6xxx_init(void);
void hi6xxx_late_init(void);
#else
static inline u32 coul_get_battery_voltage(void)
{
	return VOLTAGE_INVALID;
}

static inline s32 coul_reset(void)
{
	return 0;
}

static inline void coul_update_pmu_ocv(int32_t ocv)
{
	return;
}

static inline void chg_coul_initcall(void)
{
	return;
}

static inline void chg_coul_late_initcall(void)
{
	return;
}

static inline void coul_battery_remove_handle(void)
{
	return;
}
#endif
#endif
