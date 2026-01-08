/*
 * Copyright (c) Custom Copyright. 2013-2020. All rights reserved.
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

#ifndef __MBB_CHG_H__
#define __MBB_CHG_H__

#ifdef __FASTBOOT__
#include <stdint.h>
#include <fdrv_types.h>
#else
#include <linux/types.h>
#endif
#include "chg_cust.h"

#ifndef CHG_OK
#define CHG_OK    0
#endif
#ifndef CHG_ERROR
#define CHG_ERROR (-1)
#endif
#ifndef TRUE
#define TRUE      1
#endif
#ifndef FALSE
#define FALSE     0
#endif

#define TBAT_CHECK_INVALID 0xFFFF

enum chg_chgr_type {
	CHG_CHGR_UNKNOWN = 0,       /* 未知类型 */
	CHG_WALL_CHGR,              /* 标准充电器 */
	CHG_USB_HOST_PC,            /* USB 2.0 */
	CHG_USB_SS,                 /* USB 3.0 */
	CHG_NONSTD_CHGR,            /* 非标准充电器 */
	CHG_WIRELESS_CHGR,          /* 无线充电器 */
	CHG_EXGCHG_CHGR,            /* 对外充电器 */
	CHG_500MA_WALL_CHGR,        /* 弱充 */
	CHG_USB_OTG_CRADLE,         /* cradle */
	CHG_HVDCP_CHGR,             /* 高压充电器 */
	CHG_PD_CHGR,                /* PD充电器 */
	CHG_SUPER_CHGR,             /* 华为超级快充 */
	CHG_CHGR_INVALID            /* 充电器不可用 */
};

enum at_charge_mode {
	CHG_AT_CHARGE_DISALBE,        /* 关闭充电 */
	CHG_AT_CHARGE_ENABLE,         /* 打开充电 */
	CHG_AT_DISCHARGE_DISALBE,     /* 关闭强制放电 */
	CHG_AT_DISCHARGE_ENABLE,      /* 打开强制放电 */
	CHG_AT_START_CHARGE_SPLY,     /* 开始补电 */
	/* 用于金机等整机的烧片大电流充电 */
	CHG_AT_FACTORY_HIGH_CURRENT_CHARGE_SPLY,
	CHG_AT_CHARGE_MODE_INVALID
};

/* 查询充电状态和模式, 注意：AT模块使用,如有修改请知会AT责任田 */
struct tchrenable_type {
	s32 chg_state;
	s32 chg_mode;
};

/* AT命令读取电池电压枚举类型 */
enum at_battery_type {
	CHG_AT_BATTERY_LEVEL,
	CHG_AT_BATTERY_ADC,
	CHG_AT_BATTERY_CAPACITY,
	CHG_AT_BATTERY_CHECK,
	CHG_AT_BATTERY_INVALID
};

#if (MBB_CHG_PLATFORM_QUALCOMM == FEATURE_ON)
enum drv_start_mode {
	/* 异常开机模式，此时大部分业务都不启动, 仅提示信息 */
	DRV_START_MODE_EXCEPTION,
	DRV_START_MODE_NORMAL,   /* 正常开机 */
	DRV_START_MODE_CHARGING, /* 充电开机模式, ps 等业务不启动 */
	DRV_START_MODE_NOAPP,    /* SD卡升级第二次重启后不启动APP */
	DRV_START_MODE_MODEM,
	DRV_START_MODE_BUTT
};

enum drv_power_on_status {
	POWER_ON_STATUS_INVALID = 0x00000000,
	POWER_ON_STATUS_BOOTING = 0x00000000,
	POWER_ON_STATUS_CHARGING = 0x504F5343,
	POWER_ON_STATUS_CAPACITY_LOW = 0x504F434C,
	POWER_ON_STATUS_BATTERY_ERROR = 0x504F4245,
	POWER_ON_STATUS_FINISH_NORMAL = 0x6f656d00,
	POWER_ON_STATUS_FINISH_CHARGE = 0x59455353
};

enum drv_shutdown_reason {
	DRV_SHUTDOWN_POWER_KEY,           /* 长按 Power 键关机          */
	DRV_SHUTDOWN_BATTERY_ERROR,       /* 电池异常                   */
	DRV_SHUTDOWN_LOW_BATTERY,         /* 电池电量低                 */
	DRV_SHUTDOWN_TEMPERATURE_PROTECT, /* 过温保护关机               */
	DRV_SHUTDOWN_CHARGE_REMOVE,       /* 关机充电模式下，拔除充电器 */
	DRV_SHUTDOWN_UPDATE,              /* 关机并进入升级模式         */
	DRV_SHUTDOWN_RESET,               /* 系统软复位                 */
	DRV_SHUTDOWN_BUTT
};
#endif /* MBB_CHG_PLATFORM_QUALCOMM */

enum chgr_status {
	CHGR_NOT_ATTACH, /* 没有对内充，也没有对外充 */
	CHGR_IN_CHG, /* 对内充 */
	CHGR_EXT_CHG, /* 对外充 */
	CHGR_IN_EXT_CHG, /* 同时对内对外充 */
	CHGR_BUTT
};

/*
 * 功能描述  : 从充电模块中获取可开机的电池电压门限
 * 返 回 值  : 开机电压门限,单位mV
 */
s32 chg_get_poweron_volt(void);

/*
 * 功能描述  : 获取电池满电电量
 * 返 回 值  : 电池满电电量,单位mA/h
 */
u32 chg_get_batt_fcc(void);

/*
 * 功能描述  : 设置充电芯片进入SPM 模式
 * 返 回 值  : TRUE  : 函数执行成功
 *           : FALSE : 函数执行失败
 * 注意说明  : 该接口目前仅HI6523 芯片支持，其他芯片返回TRUE.
 */
#ifdef MBB_CHARGE
s32 chg_chip_set_spm(void);
#else
static inline s32 chg_chip_set_spm(void)
{
	return 0;
}
#endif

/* 功能描述  : 设置电池充电或者放电 */
s32 chg_tbat_charge_mode_set(enum at_charge_mode cmd, u32 arg);

/* 功能描述  : AT读接口，获取AT^TCHRENABLE设置的结果 */
s32 chg_tbat_get_tchrenable_status(struct tchrenable_type *state);

/* 功能描述  : AT^TCHRENABLE? 获取充电、放电状态 */
s32 chg_tbat_get_tchrenable_status(struct tchrenable_type *state);

/*
 * 功能描述  : TBAT AT^TCHRENABLE=?是否需要补电
 * 返 回 值  : 1:需要补电
 *             0:不需要补电
 */
s32 chg_tbat_is_batt_status_ok(void);

/*
 * 功能描述  : AT读接口
 * 输入参数  : 操作方式:读(校准前/后)电池电量还是读电压校准值
 * 输出参数  : 电池电量/电池电压校准值
 * 返 回 值  : 是否操作成功
 */
s32 chg_tbat_read(enum at_battery_type id, void *item);

/*
 * 功能描述  : AT写接口:设置电池电量校准值
 * 输入参数  : 4.2V和3.4V对应的ADC采样值
 * 返 回 值  : 是否操作成功
 */
s32 chg_tbat_write(enum at_battery_type id, void *itme);

/*
 * 功能描述  : 查询是否支持对外充电
 * 返 回 值  : 1:yes,0:no
 */
s32 chg_tbat_sfeature_inquiry_extchg(void);

/*
 * 功能描述  : 查询是否支持无线充电
 * 返 回 值  : 1:yes,0:no
 */
s32 chg_tbat_sfeature_inquiry_wireless(void);

/* 查询是否支持库仑计 1:yes,0:no */
s32 chg_tbat_sfeature_inquiry_coul(void);

/* 功能描述  : AT读接口，对外充电电路检测 */
s32 chg_extchg_mmi_test(void);

/* 查询单电池在位状态 */
u32 chg_is_bat_only(void);

/* 查询低电电压 */
s32 get_low_bat_level(void);

/* 查询电池电压ADC采集值 */
s32 chg_get_batt_volt_value(void);
/* 通知充电模块充电器状态及充电器类型信息 */
s32 chg_adapter_notify(u32 plug_in, u32 type);

#ifdef MBB_CHARGE
s32 chg_mntn_get_batt_state(void);
s32 mdrv_misc_get_charging_status(void);

#endif
/* 获取电池温度 */
#ifdef MBB_CHARGE
s32 chg_get_sys_batt_temp(void);
s32 chg_get_cur_batt_temp(void);
#else
#define DEFAULT_TEMP_VALUE (-30)
static inline s32 chg_get_sys_batt_temp(void)
{
	return DEFAULT_TEMP_VALUE;
}
static inline s32 chg_get_cur_batt_temp(void)
{
	return DEFAULT_TEMP_VALUE;
}
#endif

/* 获取面壳温度 */
s32 chg_get_sys_surface_temp(void);
/* 查询电池电压ADC采集值 */
s32 chg_boot_get_batt_volt_value(void);
bool chg_boot_is_powdown_charging(void);

#ifdef MBB_CHARGE
s32 chg_weak_charger_check_flag(void);
void chg_weak_charger_clear_flag(void);
void chg_weak_charger_drop_handle(void);
#else
static inline s32 chg_weak_charger_check_flag(void)
{
	return 0;
}

static inline void chg_weak_charger_clear_flag(void) { }
static inline void chg_weak_charger_drop_handle(void) { }
#endif

s32 mbb_detect_cc_orientation(void);

struct wireless_input {
	u32 volt;
	u32 cur;
};

enum {
	CHARGE_DISABLE,
	CHARGE_ENABLE,
	CALI_ENABLE
};

enum chg_rx_type {
	NO_RX,
	RX_BPP_5W,
	RX_APP_7P5W,
	RX_SAM_10W,
	RX_HW_10W,
	RX_HW_15W
};

enum chg_cali_type {
	CALI_SUCCESS,
	CALI_ING,
	CALI_FAIL_NO_REFREENCE_CLK_INPUT,
	CALI_FAIL_CALI_RESULT_OUT_OF_RANGE,
	CALI_FAIL_DIFFERENCE_OUT_OF_RANGE,
	CALI_FAIL_EFUSE_VERIFY_NG,
	CALI_FAIL_EFUSE_WRITE_NG,
	READ_I2C_ERR
};

s32 chg_get_wireless_rx_type(enum chg_rx_type *type);
s32 chg_get_wireless_cali_result(enum chg_cali_type *type);
s32 chg_get_ext_fw_state(void);
s32 chg_get_wireless_fw_state(void);
s32 chg_get_rx_nego_time(u32 *time);
s32 chg_get_wireless_input(struct wireless_input *input);
s32 chg_get_wireless_q_value(u8 *q_value);
s32 chg_set_wireless_enable(u8 enable);
s32 chg_get_wireless_temp(u8 *temp);
s32 chg_get_battery_removed_flag(void);
s32 mbb_type_c_doule_rp_56k(void);
bool chg_is_powdown_charging(void);
s32 chg_get_capacity(void);
s32 chg_get_coul_capacity(void);
s32 chg_get_current(void);
s32 chg_get_chgr_status(void);
void chg_bi_shutdown_pre_handle(void);

#endif /* end of __MBB_CHG_H__ */
