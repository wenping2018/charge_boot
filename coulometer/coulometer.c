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

#include "coulometer.h"
#include "charge.h"

static struct chg_coulometer *g_curr_coul;

#define func_valued(func) ((g_curr_coul != NULL) && \
			   (g_curr_coul->operations != NULL) && \
			   (g_curr_coul->operations->func != NULL))

u32 coul_get_battery_voltage(void)
{
	u32 ret = VOLTAGE_INVALID;

	if (func_valued(get_battery_voltage))
		ret = g_curr_coul->operations->get_battery_voltage();
	return ret;
}

s32 coul_get_battery_current(void)
{
	s32 ret = 0;

	if (func_valued(get_battery_current))
		ret = g_curr_coul->operations->get_battery_current();
	return ret;
}

s32 coul_reset(void)
{
	s32 ret = 0;

	if (func_valued(coul_reset))
		ret = g_curr_coul->operations->coul_reset();
	return ret;
}

void coul_update_pmu_ocv(s32 ocv)
{
	if (func_valued(update_pmu_ocv))
		g_curr_coul->operations->update_pmu_ocv(ocv);
}

void coul_battery_remove_handle(void)
{
	if (func_valued(battery_remove_handle))
		g_curr_coul->operations->battery_remove_handle();
}

static enum COULOMETER_TYPE get_support_coul_type(void)
{
	const struct chg_configure *config = chg_configure_get();

	return config->coul_type;
}

s32 chg_coulometer_register(struct chg_coulometer *coul,
			    enum COULOMETER_TYPE coul_type)
{
	enum COULOMETER_TYPE type;

	if (g_curr_coul) {
		chg_warn("coulometer has already been registered");
		return -1;
	}

	type = get_support_coul_type();
	if (coul_type != type) {
		chg_err("register coul type is not support");
		return -1;
	}
	if (!coul)
		return -1;
	if (!coul->operations)
		return -1;
	if (strlen(coul->name) == 0)
		return -1;

	g_curr_coul = coul;
	return 0;
}

s32 chg_coulometer_unregister(struct chg_coulometer *coul)
{
	if (g_curr_coul == coul) {
		g_curr_coul = NULL;
		return 0;
	}

	chg_err("coulometer is null");
	return -1;
}

void chg_coul_initcall(void)
{
	chg_info("coulometer init");
#if (defined(MBB_HI6421V700) || defined(MBB_HI6559V200))
	(void)hi6xxx_init();
#endif
}

void chg_coul_late_initcall(void)
{
#ifdef MBB_HI6421V700
	hi6xxx_late_init();
#endif
}
