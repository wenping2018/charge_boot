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

#ifndef __PLATFORM_BALONG_H__
#define __PLATFORM_BALONG_H__

#include <stdint.h>
#include "moses.h"
#include <bsp_pmu.h>

#define ADC_VALUE_INVALID  (-1)
#define I2C_MASTER_INVALID (-1)
#define FEATURE_ENABLE 1
#define LED_RED_SHOW 0

enum chg_display_type {
	DISPLAY_INVALID = -1,
	DISPLAY_OK,
	DISPLAY_FAIL,
	DISPLAY_BATTERY_LOWER,
	DISPLAY_BATTERY_BAD,
	DISPLAY_OVER_HEATED,
	DISPLAY_TEMPRATURE_LOW,
	DISPLAY_CHARGING,
	DISPLAY_MAX
};

/* ADC采集通道 */
enum chg_platform_voltage_channel {
	PLT_VOLT_CHAN_VBUS,
	PLT_VOLT_CHAN_BATTERY_ID,
	PLT_VOLT_CHAN_BATTERY_VOLTAGE,
	PLT_VOLT_CHAN_BATTERY_THERMAL,
	PLT_VOLT_CHAN_SURFACE,
	PLT_VOLT_CHAN_USBPORT,
	PLT_VOLT_CHAN_MAX
};

/* 充电相关的关机原因 */
enum chg_platform_shutdown_reason {
	PLATFORM_SHUTDOWN_BATTERY_ERROR,
	PLATFORM_SHUTDOWN_BATTERY_LOW,
	PLATFORM_SHUTDOWN_THERMAL_PROTECT,
	PLATFORM_SHUTDOWN_ADPATER_REMOVE,
	PLATFORM_SHUTDOWN_REASON_MAX
};

/* 要将充电定义的关机原因转换到平台的关机原因 */
void chg_platform_shutdown(enum chg_platform_shutdown_reason reason);
/* 跟启动模式相关的部分 */
bool chg_platform_is_powdown_charging(void);
void chg_platform_set_powdown_charging(bool);
void set_sw_power_off_by_cmdline(void);
void set_batt_voltage_by_cmdline(void);
bool chg_platform_is_ftm_mode(void);
void chg_platform_msleep(u32 msec);
void chg_platform_display(enum chg_display_type type);
s32 chg_platform_get_voltage(enum chg_platform_voltage_channel channel);
const char *get_shutdown_string(enum chg_platform_shutdown_reason reason);

struct boot_platform_interface {
	s32 (*bsp_is_power_down_charging)(void);
	void (*bsp_set_powdown_charging)(bool);
	void (*bsp_set_led_status)(const char *, s32);
	void (*bsp_lcd_show_string)(enum chg_display_type);
	s32 (*bsp_get_adc)(u32);
	void (*bsp_oled_display)(enum chg_display_type);
	s32 (*bsp_i2c_byte_data_send)(u8, u8, u8);
	s32 (*bsp_i2c_byte_data_receive)(u8, u8, u8 *);
	s32 (*bsp_get_i2c_master)(const char *);
	s32 (*bsp_pmu_reg_read)(u32, u32 *);
	s32 (*bsp_pmu_reg_write)(u32, u32);
	void *(*bsp_mem_alloc)(u32 size);
	void (*bsp_shutdown)(enum chg_platform_shutdown_reason);
	bool (*bsp_is_upload_mode)(void);
	s32 (*bsp_get_nv_info)(u16, void *, u32);
	struct device_node *(*bsp_find_compatible_node)(struct device_node *,
							const char *,
							const char *);
	void (*bsp_gpio_output)(u32, u32);
};

extern struct boot_platform_interface g_boot_platform_cb;

s32 platform_power_down_charging(void);
s32 platform_i2c_write(u8 dev, u8 reg, u8 data);
s32 platform_i2c_read(u8 dev, u8 reg, u8 *data);
s32 platform_parse_i2c_master(const void *fdt, s32 chip_node);
s32 chg_set_gpio_value(u32 gpio, s32 value);
s32 chg_get_gpio_value(u32 gpio);
s32 platform_pmu_reg_write(u32 addr, u32 value);
s32 platform_pmu_reg_read(u32 addr, u32 *value);
void *platform_mem_alloc(u32 size);
bool platform_is_upload_mode(void);
s32 platform_get_nv_info(u16 nv, void *data, u32 len);
struct device_node *platform_find_compatible_node(struct device_node *,
						  const char *,
						  const char *);
extern int bsp_sysboot_cmdline_add(const char *cmdline);
/* 使用了hiboot私有代码函数 这里是函数定义,bsp_pmu_reg_write_mask写pmu寄存器 */
extern s32 bsp_pmu_reg_write_mask(u32 pmu_id, u32 addr, u32 len, unsigned char *mask, unsigned char *value);
#endif
