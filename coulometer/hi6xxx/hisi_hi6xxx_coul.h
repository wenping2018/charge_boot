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

#ifndef __HI6XXXCOUL_H__
#define __HI6XXXCOUL_H__

#include <securec.h>
#include <types.h>
#if defined(FASTBOOT_COUL_HI6421V600)
#include "hisi_hi6421v600_coul.h"
#elif defined(FASTBOOT_COUL_HI6421V700)
#include "hisi_hi6421v700_coul.h"
#elif defined(FASTBOOT_COUL_HI6421V800)
#include "hisi_hi6421v800_coul.h"
#elif defined(FASTBOOT_COUL_HI6555V200)
#include "hisi_hi6555v200_coul.h"
#elif defined(FASTBOOT_COUL_HI6555V300)
#include "hisi_hi6555v300_coul.h"
#elif defined(FASTBOOT_COUL_HI6559V200)
#include "hisi_hi6559v200_coul.h"
#else
#warning Not supported coul type.
#endif

#define HISI_HI6XXX_COUL_MODULE_NAME_STR "hi6xxx_coul"

/* coul chip id */
#define COUL_HI6421VXXX 0x31323436
#define COUL_HI6555VXXX 0x35353536
#define COUL_HI6559VXXX 0x39353536

/* coul read/write interface */
#define smartstar_reg_read(reg) pmu_reg_read((u32)(reg))
#define smartstar_reg_write(reg, val) pmu_reg_write((u32)(reg), (u32)(val))
#define smartstar_regs_read(reg, buf, size) \
	pmu_recv_data((u32)(reg), (u8 *)(buf), (s32)(size))
#define smartstar_regs_write(reg, buf, size) \
	pmu_send_data((u32)(reg), (u8 *)(buf), (s32)(size))

/* nv save data addr in reserved memory */
#define HISI_COUL_NV_DATA_ADDR HISI_SUB_RESERVED_SCHARGE_PYHMEM_BASE
#define HISI_COUL_NV_DATA_SIZE HISI_SUB_RESERVED_SCHARGE_PYHMEM_SIZE
#define RESERVED_MEM_FOR_PMU_COUL_ADDR_512 512

/* default a/b value */
#define DEFAULT_V_OFF_A 1000000
#define DEFAULT_V_OFF_B 0
#define DEFAULT_C_OFF_A 1000000
#define DEFAULT_C_OFF_B 0
#define DEFAULT_RPCB 10000 /* uohm */
#define DEFAULT_BATTERY_OHMIC_RESISTANCE 100 /* mohm */

#define NV_SAVE_SUCCESS 1
#define NV_SAVE_FAIL 0
#define NV_READ_SUCCESS 1
#define NV_READ_FAIL 0

/* OCV refresh dense area */
#define DENSE_AREA_3200 3200
#define DENSE_AREA_3670 3670
#define DENSE_AREA_3700 3700
#define DENSE_AREA_3720 3720
#define DENSE_AREA_3810 3810
#define DENSE_AREA_3900 3900

/* battery id */
#define BATTERY_ID_MAX 1700

/* others */
#define INVALID_TO_UPDATE_FCC 0x8000
#define NORMAL_TEMP 25
#define R_COUL_MOHM 10 /* default resisitance mohm */
#define ABNORMAL_BATT_TEMPERATURE_LOW (-40)
#define ABNORMAL_BATT_TEMPERATURE_HIGH 80
#define SAVED_OCV_VALID_TIME (60 * 60 * 24)
#define OCV_VALID_TIME (60 * 20)
#define FLAG_USE_CLAC_OCV 0xABCD
#define HISI_COUL_NV_NAME "HICOUL"
#define HISI_BAT_CALIBRATION_NV_NAME "BATCALI"
#define HISI_COUL_NV_NUM 316
#define HISI_BAT_CALIBRATION_NV_NUM 317
#define ADC_BATT_TEMP 10 /* ADC_RTMP */
#define INVALID_TEMP (-99)
#define ADC_BATT_ID 11 /* ADC_VBATMON */
#define INVALID_BATT_ID_VOL (-999)
#define TEMP_OCV_ALLOW_CLEAR 5 /* ocv update temperature limit */

#define LOCK 1
#define UNLOCK 0

/* nv struct only for a/b */
struct coul_cali_nv_info {
	int v_offset_a;
	int v_offset_b;
	int c_offset_a;
	int c_offset_b;
};
#endif
