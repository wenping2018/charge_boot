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

#include "charging_chip.h"
#include "charge.h"
#include <fdrv_memory_layout.h>

#define CHARGING_CHIP_ERR (-1)

#define func_check_call(func, ret)					\
	do {								\
		if (g_curr_chip && g_curr_chip->operations->func)	\
			(ret) = g_curr_chip->operations->func();	\
	} while (0)

#define func_check_call_one(func, para, ret)				\
	do {								\
		if (g_curr_chip && g_curr_chip->operations->func)	\
			(ret) = g_curr_chip->operations->func(para);	\
	} while (0)

static struct chg_chip *g_curr_chip;
static struct list chips_list = LIST_MEM_INIT(chips_list);
static void chg_set_boot_charge_para(void);

static s32 chg_is_valid_chip(struct chg_chip *chip)
{
	if ((chip == NULL) || (chip->probe == NULL) ||
		(chip->operations == NULL) || (strlen(chip->name) == 0))
		return -1;
	return 0;
}

s32 chg_chip_register(struct chg_chip *chip)
{
	struct chg_chip *in_list = NULL;

	if (chg_is_valid_chip(chip) != 0)
		return -1;

	chg_list_for_every_entry(&chips_list, in_list, struct chg_chip, entry) {
		if (in_list == chip) {
			chg_err("%s already in list", chip->name);
			return 0;
		}
	}

	chg_list_init(&chip->entry);
	chg_list_add_tail(&chips_list, &chip->entry);
	return 0;
}

s32 chg_external_chip_register(struct chg_chip *chip)
{
	if ((chg_is_valid_chip(chip) != 0) || (chip->probe(chip) != 0))
		return -1;

	g_curr_chip = chip;
	chg_set_boot_charge_para();
	return 0;
}

s32 chg_chip_i2c_write_byte(struct chg_chip *chip, u8 reg, u8 value)
{
	if (!chip)
		return I2C_VALUE_INVALID;

	return platform_i2c_write(chip->address, reg, value);
}

s32 chg_chip_i2c_read_byte(struct chg_chip *chip, u8 reg)
{
	s32 ret;
	u8 byte = 0;

	if (!chip)
		return I2C_VALUE_INVALID;

	ret = platform_i2c_read(chip->address, reg, &byte);
	if (ret < 0)
		return ret;
	return (s32)byte;
}

s32 chip_set_input_current(u32 current_ma)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("current_ma = %d", current_ma);
	func_check_call_one(set_input_current, current_ma, ret);
	return ret;
}

bool chip_is_ic_charging(void)
{
	bool ret = false;

	func_check_call(is_ic_charging, ret);
	chg_trace("%d", (s32)ret);
	return ret;
}

bool chip_is_charger_present(void)
{
	bool ret = false;

	func_check_call(is_charger_present, ret);
	return ret;
}

s32 chip_get_raw_temperature(void)
{
    s32 ret = ZEROK;
    func_check_call(get_raw_temperature, ret);
    return ret;
}

s32 chip_set_charger_enable(bool enable)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("enable=%d", (s32)enable);
	func_check_call_one(set_charge_enable, enable, ret);
	return ret;
}

s32 chip_reset_ic_watchdog_timer(void)
{
	s32 ret = CHARGING_CHIP_ERR;

	func_check_call(rst_watchdog_timer, ret);
	return ret;
}

s32 chip_set_dpm_volt(u32 dpm_val)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("dpm_val=%d", (s32)dpm_val);
	func_check_call_one(set_dpm_volt, dpm_val, ret);
	return ret;
}

s32 chip_set_precharge_cur(u32 cur)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("cur=%d", (s32)cur);
	func_check_call_one(set_precharge_current, cur, ret);
	return ret;
}

s32 chip_set_input_cur(u32 cur)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("cur=%d", (s32)cur);
	func_check_call_one(set_input_current, cur, ret);
	return ret;
}

s32 chip_set_charge_cur(u32 cur)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("cur=%d", (s32)cur);
	func_check_call_one(set_charge_cur, cur, ret);
	return ret;
}

s32 chip_set_term_current(u32 cur)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("cur=%d", (s32)cur);
	func_check_call_one(set_term_current, cur, ret);
	return ret;
}

s32 chip_set_charge_cv(u32 volt)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("volt=%d", (s32)volt);
	func_check_call_one(set_charge_cv, volt, ret);
	return ret;
}

s32 chip_set_precharge_thold(u32 pre_vol)
{
	s32 ret = CHARGING_CHIP_ERR;

	chg_trace("pre_vol=%d", (s32)pre_vol);
	func_check_call_one(set_precharge_thold, pre_vol, ret);
	return ret;
}

static void chg_set_boot_charge_para(void)
{
	const struct chg_configure *config = chg_configure_get();

	(void)chip_set_precharge_thold(config->trickle_exit_volt);
	(void)chip_set_precharge_cur(config->trickle_current);
	(void)chip_set_charge_cur(config->trickle_current);
	(void)chip_set_charge_cv(config->cv_volt);
	(void)chip_set_dpm_volt(config->dpm_volt);
}

void chg_chip_probe(void)
{
	struct chg_chip *chip = NULL;
	s32 ret;

	chg_list_for_every_entry(&chips_list, chip, struct chg_chip, entry) {
		ret = chip->probe(chip);
		chg_info("chip:%s probe return %d", chip->name, ret);
		if (ret != 0)
			continue;

		g_curr_chip = chip;
		chg_set_boot_charge_para();
		chg_trace("use chip:%s", chip->name);
		break;
	}
}

void chg_chip_do_initcall(void)
{
    (void)SC89601D_init();
    (void)SGM41513_init();
}

