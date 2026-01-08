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

#include "ext_charge.h"
#include <osl_types.h>
#include <osl_list.h>
#include "charge.h"
#include <fdrv_memory_layout.h>

#define INVAILD_EXTCHG_TEMP 60
#define MIN_EXTCHG_TEMP 55
#define RET_ERROR (-1)

#define ext_func_check_call(func, ret)					\
	do {								\
		if (g_curr_ext_chip && g_curr_ext_chip->operations->func) \
			(ret) = g_curr_ext_chip->operations->func();	\
	} while (0)
#define ext_func_check_call_one_para(func, ret, p1) \
	do { \
		if (g_curr_ext_chip && g_curr_ext_chip->operations->func) \
			(ret) = g_curr_ext_chip->operations->func(p1); \
	} while (0)

static struct ext_chip *g_curr_ext_chip;
static LIST_HEAD(g_ext_chips_list);

s32 ext_chip_register(struct ext_chip *chip)
{
	if (!chip)
		return -1;
	if (!chip->probe)
		return -1;
	if (!chip->operations)
		return -1;
	if (strlen(chip->name) == 0)
		return -1;

	INIT_LIST_HEAD(&chip->entry);
	list_add_tail(&chip->entry, &g_ext_chips_list);

	return 0;
}

bool ext_open_default_chg(void)
{
	bool ret = false;

	ext_func_check_call(open_default_chg, ret);
	chg_info("ret = %d", ret);
	return ret;
}

bool ext_open_min_chg(void)
{
	bool ret = false;

	ext_func_check_call(open_min_chg, ret);
	chg_info("ret = %d", ret);
	return ret;
}

s32 ext_set_usb_c_out_en(bool enable)
{
	s32 ret = RET_ERROR;

	ext_func_check_call_one_para(set_usb_c_out_en, ret, enable);
	chg_info("enable = %d", enable);
	return ret;
}

s32 ext_set_usb_a_out_en(bool enable)
{
	s32 ret = RET_ERROR;

	ext_func_check_call_one_para(set_usb_a_out_en, ret, enable);
	chg_info("enable = %d", enable);
	return ret;
}

s32 ext_set_wireless_out_en(bool enable)
{
	s32 ret = -1;

	ext_func_check_call_one_para(set_wireless_out_en, ret, enable);
	chg_info("enable = %d", enable);
	return ret;
}

bool ext_is_port_a_attach_device(void)
{
	bool attach = false;

	ext_func_check_call(is_port_a_attach, attach);
	chg_trace("port a attach = %d", attach);
	return attach;
}

bool ext_is_port_c_attach_device(void)
{
	bool attach = false;

	ext_func_check_call(is_port_c_attach, attach);
	chg_trace("port c attach = %d", attach);
	return attach;
}

bool ext_clr_irq(void)
{
	bool ret = false;

	ext_func_check_call(clr_irq, ret);
	return ret;
}

static bool extchg_tbatt_can_chg(s32 batt_temp)
{
	chg_info("batt_temp=%d", batt_temp);
	if ((batt_temp >= INVAILD_EXTCHG_TEMP) ||
	    (batt_temp <= BATT_NOT_PRESENCE_TEMP)) {
		ext_set_wireless_out_en(false);
		ext_set_usb_a_out_en(false);
		ext_set_usb_c_out_en(false);
		return false;
	}
	return true;
}

static bool extchg_vbatt_can_chg(void)
{
	s32 vbatt = chg_boot_get_batt_volt_value();
	const struct chg_configure *config = chg_configure_get();

	chg_info("vbatt=%d", vbatt);
	if (vbatt <= config->power_on_volt) {
		ext_set_wireless_out_en(false);
		ext_set_usb_a_out_en(false);
		ext_set_usb_c_out_en(false);
		return false;
	}
	return true;
}

static s32 extchg_chip_probe(s32 master)
{
	s32 ret;
	struct ext_chip *chip = NULL;

	list_for_each_entry(chip, &g_ext_chips_list, entry) {
		ret = bsp_i2c_slave_register(master, chip->address);
		if (ret != 0)
			continue;

		ret = chip->probe(chip);
		chg_info("chip:%s probe return %d", chip->name, ret);
		if (ret != 0) {
			bsp_i2c_slave_unregister(master, chip->address);
			continue;
		}

		g_curr_ext_chip = chip;
		chg_trace("use chip:%s", chip->name);
		return 0;
	}

	return -1;
}

static void extchg_init_protocol(s32 batt_temp)
{
	if (batt_temp > MIN_EXTCHG_TEMP)
		ext_open_min_chg();
}

static void extchg_chip_init(void)
{
	rt7885_init();
}

void chg_extchg_init(void)
{
	s32 ret;
	s32 extchg_node;
	s32 master;
	s32 batt_temp;
	unsigned long acore_dts_addr;
	unsigned int acore_dts_size;
	const void *fdt = NULL;

	acore_dts_addr = mdrv_mem_region_get("acore_dts_ddr", &acore_dts_size);
	if (acore_dts_addr == 0 || acore_dts_size == 0) {
		chg_trace("get acore_dts_addr failed");
		return;
	}
	fdt = (const void *)acore_dts_addr;

	if (chg_no_err_handle()) {
		chg_trace("ftm mode and no battery up can't ext charge");
		return;
	}
	if (platform_is_upload_mode()) {
		chg_trace("dload mode can't ext charge");
		return;
	}

	extchg_chip_init();
	extchg_node = fdt_node_offset_by_compatible(fdt, -1,
						    "mbb,ext_charge");
	if (extchg_node < 0) {
		chg_warn("find wireless_node node fail");
		return;
	}

	master = platform_parse_i2c_master(fdt, extchg_node);
	if (master < 0)
		return;

	ret = extchg_chip_probe(master);
	if (ret) {
		chg_err("no extchg chip");
		return;
	}

	batt_temp = chg_get_batt_temperature();
	if (extchg_tbatt_can_chg(batt_temp) == false) {
		chg_trace("batt is over temp, can't quick charge");
		return;
	}
	if (extchg_vbatt_can_chg() == false) {
		chg_trace("batt is too low, ext charge");
		return;
	}

	extchg_init_protocol(batt_temp);
	ext_set_wireless_out_en(true);
}

