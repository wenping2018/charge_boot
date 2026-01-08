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

#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <stdint.h>
#include <libfdt.h>

#define DIVISION_NUM 2
#define NULL_CHIP_EN_GPIO -1
struct volt_to_temp {
	s32 temperature;
	u32 voltage;
};

struct adc_parameter {
	u32 batt_id_chan;
	u32 batt_volt_chan;
	u32 batt_volt_division[DIVISION_NUM];
	u32 vbus_volt_chan;
	u32 vbus_division[DIVISION_NUM];
	u32 batt_temp_chan;
	u32 usb_temp_chan;
	u32 surface_temp_chan;
};

enum chg_display_device {
	DISPLAY_DEVICE_LED,
	DISPLAY_DEVICE_LCD,
	DISPLAY_DEVICE_OLED,
	DISPLAY_DEVICE_MAX
};

enum {
	OVERTEMP_ALL_LED_BLINK,
	OVERTEMP_BATT_LED_BLINK,
	OVERTEMP_LED_TYPE_INVALID
};

enum chg_configure_init_status {
    CHG_CFG_INIT_OK,
    CHG_CFG_INIT_FAIL
};

struct stabilivolt_parameter {
	u32 enable;
};

struct batt_volt_theory {
	s32 theory_min_volt;
	s32 theory_max_volt;
};

struct chg_configure {
	s32 chip_en_gpio;
	enum chg_display_device display_dev;
	enum chg_configure_init_status chg_configure_done;
	u32 trickle_current;
	u32	sw_power_off;
	u32 trickle_exit_volt;
	u32 led_overtemp_type; /* 过温停充led灯显示类型 */
	u32 led_batt_err_type;
	u32 over_temp_shutdown_show;
	u32 led_lte_support;
	u32 led_batt_support;
	u32 led_breath_support;
	u32 led_msg_support;
	u32 over_temp_show;
	u32 cv_volt;
	u32 dpm_volt;
	/* 退出boot阶段的涓充、进入kernel的门限电压 */
	s32  exit_boot_chg_volt;
	s32  power_on_volt;
	struct adc_parameter adc_para;
	u32 coul_r_pcb;
	s32 coul_type;
	u32 r_coul_mohm;
	s32 current_offset_a;
	struct batt_volt_theory theory_volt;
	/* V-T表 */
	u32 batt_temp_vt_num;
	struct volt_to_temp *batt_temp_vt;
	// u32 wireless_en_gpio; 暂时不用
	u32 use_hisi_code;
	u32 extchg_enable;
	// u32 rt7885_reset_gpio; 暂时不用
	u32 gpio_wakeup_mode;
	struct stabilivolt_parameter stabilivolt_para;
};

u32 chg_is_use_hisi_code(void);
void set_chg_configure(enum chg_configure_init_status status);
enum chg_configure_init_status chg_configure_is_done(void);
void chg_configure_init(void);
const struct chg_configure *chg_configure_get(void);
bool chg_chip_set_cd(bool enable);
u32 chg_support_extchg(void);

#endif
