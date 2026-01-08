/*
 * Copyright (c) TD Tech Ltd. 2022-2022. All rights reserved.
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

#include <malloc.h>
#include "charge.h"
#include "platform_gen.h"
#include "ext_charge.h"
#include "fdrv_gpio.h"
#include "mbb_sysboot.h"
#include <bsp_sram_def_mbb.h>
#include <bsp_adc.h>
#include <fdrv_i2c.h>
#include <fdrv_timer.h>
#include <bsp_pmu.h>
#include <key_boot.h>
#include <bsp_nva.h>
#include <nva_stru.h>
#include <nva_id.h>
#ifdef MBB_LED
#include "led_boot.h"
#endif
#ifdef MBB_LCD
#include "fdrv_lcd.h"
#endif

#define NV_OFFSET 0
#define POWER_DOWN_CHARGING 1
#define I2C_TRANS_RETRY_TIMES 3
#define I2C_ERROR (-1)

static void moses_set_powdown_charging(bool pw_flag);
static s32 moses_is_power_down_charging(void);
static void moses_lcd_show_string(enum chg_display_type type);
static void moses_set_led_status(const char *led_name, s32 onoff);
s32 moses_get_adc(u32 channel_id);
static void moses_oled_display(enum chg_display_type type);
static s32 moses_i2c_byte_data_send(u8 dev, u8 reg, u8 data);
static s32 moses_i2c_byte_data_receive(u8 dev, u8 reg, u8 *data);
static s32 moses_get_i2c_master(const char *name);
static s32 moses_pmu_reg_read(u32 addr, u32 *value);
static s32 moses_pmu_reg_write(u32 addr, u32 value);
static void *moses_bsp_mem_alloc(u32 size);
static void moses_bsp_shutdown(enum chg_platform_shutdown_reason reason);
static bool moses_is_upload_mode(void);
static struct device_node *moses_find_compatible_node(struct device_node *from,
	const char *type, const char *compat);
static s32 moses_bsp_get_nv_info(u16 nv, void *data, u32 len);
static void moses_gpio_output(u32 gpio, u32 value);

struct boot_platform_interface g_boot_platform_cb = {
	.bsp_is_power_down_charging = moses_is_power_down_charging,
	.bsp_set_powdown_charging = moses_set_powdown_charging,
	.bsp_set_led_status = moses_set_led_status,
	.bsp_lcd_show_string = moses_lcd_show_string,
	.bsp_get_adc = moses_get_adc,
	.bsp_oled_display = moses_oled_display,
	.bsp_i2c_byte_data_send = moses_i2c_byte_data_send,
	.bsp_i2c_byte_data_receive = moses_i2c_byte_data_receive,
	.bsp_get_i2c_master = moses_get_i2c_master,
	.bsp_pmu_reg_read = moses_pmu_reg_read,
	.bsp_pmu_reg_write = moses_pmu_reg_write,
	.bsp_mem_alloc = moses_bsp_mem_alloc,
	.bsp_shutdown = moses_bsp_shutdown,
	.bsp_is_upload_mode = moses_is_upload_mode,
	.bsp_get_nv_info = moses_bsp_get_nv_info,
	.bsp_find_compatible_node = moses_find_compatible_node,
	.bsp_gpio_output = moses_gpio_output,
};

#ifdef MBB_LCD
static const char * const g_lcd_string_table[] = {
	NULL,
	NULL,
	"Low Battery",
	"Battery Error",
	"Battery Overtemp",
	"Battery Lowtemp",
	"Charging",
};
#endif

static s32 moses_is_power_down_charging(void)
{
    power_off_reboot_flag_e reboot_reason;
    power_on_start_reason_e start_reason;

    reboot_reason = last_shutdown_reason_get();
    start_reason = boot_get_start_reason();
    /* 设置关机充电标志 */
    if (start_reason == POWER_ON_REASON_CHARGE) {
        chg_trace("start_reason by charger");
        return POWER_DOWN_CHARGING;
    }

    if ((reboot_reason == POWER_OFF_REASON_OVER_TEMP) ||
        (reboot_reason == POWER_OFF_REASON_LOW_BATTERY) ||
        (reboot_reason == POWER_OFF_REASON_BY_CHARGE)) {
        chg_trace("reboot_reason:%d", reboot_reason);
        return POWER_DOWN_CHARGING;
    }
    return 0;
}

static void moses_set_powdown_charging(bool pw_flag)
{
	bsp_sysboot_set_charger_flag(pw_flag);

	if (pw_flag == true)
		*(u32 *)SRAM_MBB_PD_CHARGE_ADDR = SRAM_MBB_PD_CHARGE_ON;
	else
		*(u32 *)SRAM_MBB_PD_CHARGE_ADDR = SRAM_MBB_PD_CHARGE_OFF;
}

static void moses_set_led_status(const char *led_name, s32 onoff)
{
#ifdef MBB_LED
	led_boot_status_set(led_name, onoff);
#else
	chg_trace("do not config and support MBB_LED %s %d", led_name, onoff);
#endif
}

static void moses_oled_display(enum chg_display_type type)
{
#ifdef MBB_OLED
	oled_boot_chg_display(type);
#else
	chg_trace("do not config and support MBB_OLED %d", type);
#endif
}

static void moses_lcd_show_string(enum chg_display_type type)
{
#ifdef MBB_LCD
	if (type < DISPLAY_MAX) {
		chg_info("LCD show string:%s", g_lcd_string_table[type]);
		(void)balong_lcd_display_allblack();
		lcd_show_string(g_lcd_string_table[type]);
	}
#else
	chg_trace("do not config MBB_LCD");
#endif
}

s32 moses_get_adc(u32 channel_id)
{
	s32 ret;
	u16 value;

	ret = bsp_adc_convert(channel_id, &value);
	if (ret < 0) {
		chg_err("err %d!", ret);
		return ret;
	}
    chg_err("moses_get_adc [%d:%d]", channel_id, value);
	return value;
}

static s32 moses_i2c_byte_data_send(u8 dev, u8 reg, u8 data)
{
	s32 ret = I2C_ERROR;
	s32 i;

	for (i = 0; i < I2C_TRANS_RETRY_TIMES; i++) {
		ret = bsp_i2c_byte_data_send(dev, reg, data);
		if (!ret)
			break;
		/* 读写寄存器之间间隔1ms, 防止频繁访问返回错误 */
		mdelay(1);
	}

	if (i == I2C_TRANS_RETRY_TIMES)
		chg_mlog_error("i2c_write reg[0x%x],value[0x%x],err %d",
			       reg, data, ret);
	return ret;
}

static s32 moses_i2c_byte_data_receive(u8 dev, u8 reg, u8 *data)
{
	s32 ret = I2C_ERROR;
	s32 i;

	for (i = 0; i < I2C_TRANS_RETRY_TIMES; i++) {
		ret = bsp_i2c_byte_data_receive(dev, reg, data);
		if (!ret)
			break;
		/* 读写寄存器之间间隔1ms, 防止频繁访问返回错误 */
		mdelay(1);
	}

	if (i == I2C_TRANS_RETRY_TIMES)
		chg_mlog_error("i2c_read reg[0x%x] err %d", reg, ret);

	return ret;
}

static s32 moses_get_i2c_master(const char *name)
{
	if (strncmp(name, "i2c0", strlen("i2c0")) == 0)
		return (s32)I2C_MASTER0;
	if (strncmp(name, "i2c1", strlen("i2c1")) == 0)
		return (s32)I2C_MASTER1;
	chg_err("name %s do not match", name);
	return I2C_MASTER_INVALID;
}

static s32 moses_pmu_reg_read(u32 addr, u32 *value)
{
	s32 err;

	err = bsp_pmic_reg_read(addr, value);
	if (err != 0)
		return err;
	return 0;
}

static s32 moses_pmu_reg_write(u32 addr, u32 value)
{
	s32 err;

	err = bsp_pmic_reg_write(addr, value);
	if (err != 0)
		return err;
	return 0;
}

static void *moses_bsp_mem_alloc(u32 size)
{
	return mem_reserve(size);
}

static void moses_bsp_shutdown(enum chg_platform_shutdown_reason reason)
{
	chg_trace("power off by reason = %s", get_shutdown_string(reason));

	if (can_short_press_boot() &&
	    (reason == PLATFORM_SHUTDOWN_ADPATER_REMOVE)) {
		chg_trace("can_short_press_boot");
		return;
	}
	ext_set_wireless_out_en(false);
	/* boot充电模块发起关机前，清除对外充电中断状态，否则中断导致不停重启 */
	(void)ext_clr_irq();
	boot_power_off();
}

static bool moses_is_upload_mode(void)
{
	struct mbb_smem_info *smem_data = NULL;
	smem_data = (struct mbb_smem_info *)SRAM_DLOAD_ADDR;
	if (!smem_data)
		return false;

	if ((smem_data->smem_dload_flag == SMEM_DLOAD_FLAG_NUM) ||
	    (smem_data->smem_switch_pcui_flag == SMEM_SWITCH_PUCI_FLAG_NUM))
		return true;

	return false;
}

static s32 moses_bsp_get_nv_info(u16 nv, void *data, u32 len)
{
	s32 ret;

	ret = bsp_nv_read(nv, data, len);
	if (ret != 0) {
		chg_err("bsp_nv_read %d fail ret = %d", nv, ret);
		return ADC_VALUE_INVALID;
	}

	return 0;
}

static struct device_node *moses_find_compatible_node(struct device_node *from,
	const char *type, const char *compat)
{
	return of_find_compatible_node(KERNEL_DTB, from, type, compat);
}

static void moses_gpio_output(u32 gpio, u32 value)
{
	gpio_direction_output(gpio, value);
}
