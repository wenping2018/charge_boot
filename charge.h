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

#ifndef __CHARGE_H__
#define __CHARGE_H__

#include <mbb_chg.h>

#if (MBB_CHG_PLATFORM_QUALCOMM == FEATURE_ON)
#include <debug.h>
#include <stdint.h>
#include <list.h>
#include <libfdt.h>
#include <dev_tree.h>
#endif
#include "platform_gen.h"
#include "charging_chip.h"
#include "mbb_chg.h"
#include "chg_config.h"
#include <fdrv_list.h>
#define min_t(a, b) ((a) > (b) ? (b) : (a))
#define max_t(a, b) ((a) < (b) ? (b) : (a))
#define VOLTAGE_INVALID (-1)
#define BATT_STOP_CHARGINE_LOW_TEMP 0
#define BATT_STOP_CHARGINE_HIGH_TEMP 55
/* 电池在位检测温度门限 */
#define BATT_NOT_PRESENCE_TEMP (-30)

/* 日志打印级别 */
enum chg_log_level_type {
	CHG_LOG_ERR,
	CHG_LOG_WARN,
	CHG_LOG_INFO,
	CHG_LOG_DEBUG,
	CHG_LOG_MAX
};

struct vbat_calibration_type {
	u16 min_value;
	u16 max_value;
};

struct powerup_mode {
	u8 no_battery_powerup_enable;
	u8 exception_poweroff_poweron_enable;
	u8 low_battery_poweroff_disable;
	u8 log_level;
};

/* 控制log级别 */
extern s32 g_chg_log_level;

#if (MBB_CHG_PLATFORM_BALONG == FEATURE_ON)
#define chg_dbg(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_DEBUG)			\
			cprintf("[BootCHG][D]: <%s> "fmt"\n", __func__,	\
				##__VA_ARGS__);				\
	} while (0)

#define chg_warn(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_WARN)			\
			cprintf("[BootCHG][W]: <%s> "fmt"\n", __func__,	\
				##__VA_ARGS__);				\
	} while (0)

#define chg_info(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_INFO)			\
			cprintf("[BootCHG][I]: <%s> "fmt"\n", __func__,	\
				##__VA_ARGS__);				\
	} while (0)

#define chg_err(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_ERR)			\
			cprintf("[BootCHG][E]: <%s> "fmt"\n", __func__,	\
				##__VA_ARGS__);				\
	} while (0)

#define chg_trace(fmt, ...) cprintf("[BootCHG][T]: <%s>"fmt"\n", __func__, \
				    ##__VA_ARGS__)
#else /* MBB_CHG_PLATFORM_QUALCOMM == FEATURE_ON) */
#define chg_dbg(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_DEBUG)			\
			dprintf(INFO, "[BootCHG][D]: <%s> "fmt"\n", __func__, \
				##__VA_ARGS__);				\
	} while (0)

#define chg_warn(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_WARN)			\
			dprintf(INFO, "[BootCHG][W]: <%s> "fmt"\n", __func__, \
				##__VA_ARGS__);				\
	} while (0)

#define chg_info(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_INFO)			\
			dprintf(INFO, "[BootCHG][I]: <%s> "fmt"\n", __func__, \
				##__VA_ARGS__);				\
	} while (0)

#define chg_err(fmt, ...)						\
	do {								\
		if (g_chg_log_level > CHG_LOG_ERR)			\
			dprintf(INFO, "[BootCHG][E]: <%s> "fmt"\n", __func__, \
				##__VA_ARGS__);				\
	} while (0)

#define chg_trace(fmt, ...)						\
	dprintf(INFO, "[BootCHG][T]: <%s> "fmt"\n", __func__,		\
		##__VA_ARGS__);
#endif

#define mlog_print(format, ...)
#define chg_mlog_info(fmt, ...)  chg_info(fmt, ##__VA_ARGS__)
#define chg_mlog_fatal(fmt, ...) chg_err(fmt, ##__VA_ARGS__)
#define chg_mlog_error(fmt, ...) chg_err(fmt, ##__VA_ARGS__)
#define chg_mlog_warn(fmt, ...)  chg_warn(fmt, ##__VA_ARGS__)

bool chg_no_err_handle(void);
bool chg_batt_present(void);
s32 chg_get_batt_temperature(void);
#if (MBB_CHG_PLATFORM_QUALCOMM == FEATURE_ON)
void chg_boot_init(void);
void chg_boot_late_init(void);
#endif
void chg_boot_process(void);

#endif
