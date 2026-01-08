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

#ifndef __CHIP_H__
#define __CHIP_H__

#include "charge.h"
#include "platform_gen.h"
#include <fdrv_list.h>
/*
 * 充电芯片抽象
 * 具体的芯片驱动代码要向其注册自己
 */
#ifndef __init
#define __init
#endif

#define I2C_VALUE_INVALID (-1)

#define CHG_CHIP_NAME_SIZE 64
/* 充电初始化默认参数 */
#define CHG_DEFAULT_INPUT_CUR 500
#define CHG_DEFAULT_CUR 500
#define CHG_DEFAULT_CV 4200
#define CHG_DEFAULT_TERM_CUR 150
#define CHG_DEFAULT_BOOST_CUR 500
#define ZEROK (-273)
enum chg_safety_timer_value {
	CHG_4HOUR_SAFETY_TIMER,
	CHG_5HOUR_SAFETY_TIMER,
	CHG_6HOUR_SAFETY_TIMER,
	CHG_8HOUR_SAFETY_TIMER,
	CHG_10HOUR_SAFETY_TIMER,
	CHG_12HOUR_SAFETY_TIMER,
	CHG_14HOUR_SAFETY_TIMER,
	CHG_16HOUR_SAFETY_TIMER,
	CHG_20HOUR_SAFETY_TIMER,
	CHG_DISABLE_SAFETY_TIMER
};

enum chg_watchdog_timer_value {
	CHG_DISABLE_WATCHDOG_TIMER,
	CHG_8S_WATCHDOG_TIMER,
	CHG_40S_WATCHDOG_TIMER,
	CHG_80S_WATCHDOG_TIMER,
	CHG_160S_WATCHDOG_TIMER
};

enum chg_dcdc_vbus_stat {
	CHG_STAT_UNKNOWN,
	CHG_STAT_USB_HOST,
	CHG_STAT_CDP_PORT,
	CHG_STAT_DCP_PORT,
	CHG_STAT_RESERVED,
	CHG_STAT_UNKNOWN_500MA,
	CHG_STAT_NON_ADAPTER,
	CHG_STAT_OTG
};

enum chg_chrg_stat {
	CHG_STAT_NOT_CHARGING,
	CHG_STAT_PRE_CHARGING,
	CHG_STAT_FAST_CHARGING,
	CHG_STAT_TAPER_CHARGING,
	CHG_STAT_CHARGE_DONE
};

enum chg_otg_fault {
	CHG_OTG_NORMAL,
	CHG_OTG_OCP_OVP
};

struct chg_ic_status {
	bool chgr_present;
	bool usb_uv;
	enum chg_chrg_stat chrg_stat;
	enum chg_otg_fault otg_fault;
};

enum chg_stop_reason {
	CHG_STOP_COMPLETE,
	CHG_STOP_TIMEOUT,
	CHG_STOP_INVALID_TEMP,
	CHG_STOP_BY_SW,
	CHG_STOP_SUPPLY_ERR,
	CHG_STOP_BAT_ERR,
	CHG_STOP_OTHER_REASON
};

struct chg_chip_buck_charging {
	s32 (*set_input_current)(u32 current_ma);
	/* 设置预冲充电电流 */
	s32 (*set_precharge_current)(u32 cur);
	/* 设置充电电流 */
	s32 (*set_charge_cur)(u32 cur);
	/* 设置截止电流 */
	s32 (*set_term_current)(u32 cur);
	/* 使能对电池充电 */
	s32 (*set_charge_enable)(bool enable);
	/* 设置CV电压 */
	s32 (*set_charge_cv)(u32 volt);
	/* 开关charger ic */
	s32 (*set_suspend_mode)(bool enable);
	/* 设置DPM电压 */
	s32 (*set_dpm_volt)(u32 dpm_val);
	/* 复位看门狗 */
	s32 (*rst_watchdog_timer)(void);
	/* 设置充电芯片进入SPM */
	s32 (*set_chip_spm)(void);
	/* 打开截至电流停充功能 */
	s32 (*set_term_enable)(s32 enable);
	/* 设置VBUS充电挡位 */
	s32 (*set_vbus_vset)(u32 volt);
	/* 获取停充原因 */
	enum chg_stop_reason (*get_stop_chg_reason)(void);
	/* dump充电芯片寄存器信息 */
	s32 (*dump_ic_hwinfo)(void);
	/* 设定充电芯片对电池的预充电压门限 */
	s32 (*set_precharge_thold)(u32 pre_vol);
	/* 获取当前VBUS的电压 */
	s32 (*get_vbus)(s32 *value);
	/* 芯片是否在充电状态 */
	bool (*is_ic_charging)(void);
	/* 充电器是否在位 */
	bool (*is_charger_present)(void);
	/* 芯片是否在充电状态 */
    s32 (*get_raw_temperature)(void);
    /* 充电ic上测量ntc */
};

struct chg_chip {
	const char name[CHG_CHIP_NAME_SIZE];
	u8 address;
	struct list entry;
	struct i2c_client *client;
	/* 返回0表示匹配成功 */
	s32 (*probe)(struct chg_chip *);
	struct chg_chip_buck_charging *operations;
};

void chg_chip_probe(void);
void chg_chip_do_initcall(void);
s32 chg_chip_register(struct chg_chip *chip);
s32 chg_external_chip_register(struct chg_chip *chip);
s32 chg_chip_i2c_write_byte(struct chg_chip *chip, u8 reg, u8 value);
s32 chg_chip_i2c_read_byte(struct chg_chip *chip, u8 reg);

/* 充电芯片对外提供的接口列表 */
s32 chip_set_input_current(u32 current_ma);
bool chip_is_ic_charging(void);
bool chip_is_charger_present(void);
s32 chip_set_charger_enable(bool enable);
s32 chip_reset_ic_watchdog_timer(void);
s32 chip_set_dpm_volt(u32 dpm_val);
s32 chip_set_precharge_cur(u32 cur);
s32 chip_set_input_cur(u32 cur);
s32 chip_set_charge_cur(u32 cur);
s32 chip_set_term_current(u32 cur);
s32 chip_set_charge_cv(u32 volt);
s32 chip_set_precharge_thold(u32 pre_vol);
s32 chip_get_raw_temperature(void);
/* 具体的芯片驱动的初始化函数 */
#ifdef MBB_CHG_BQ25601
s32 bq25601_init(void);
#else
static inline s32 bq25601_init(void)
{
	return 0;
}
#endif

#ifdef MBB_CHG_RT9466
s32 rt9466_init(void);
#else
static inline s32 rt9466_init(void)
{
	return 0;
}
#endif

#ifdef MBB_CHG_RT9471
s32 rt9471_init(void);
#else
static inline s32 rt9471_init(void)
{
	return 0;
}
#endif

#ifdef MBB_CHG_BQ24196
s32 bq24196_init(void);
#else
static inline s32 bq24196_init(void)
{
	return 0;
}
#endif

#ifdef MBB_CHG_HI6523
s32 hi6523_init(void);
#else
static inline s32 hi6523_init(void)
{
	return 0;
}
#endif

#ifdef MBB_CHG_SCHARGER_V600
s32 hi6526_init(void);
#else
static inline s32 hi6526_init(void)
{
	return 0;
}
#endif

#ifdef MBB_CHG_SMB1351
s32 smb1351_init(void);
#else
static inline s32 smb1351_init(void)
{
	return 0;
}
#endif
s32 SC89601D_init(void);
s32 SGM41513_init(void);
#endif
