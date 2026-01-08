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

#ifndef __HI6421V700COUL_H__
#define __HI6421V700COUL_H__

#include "charge.h"
/* coul type define */
#define COUL_TYPE COULOMETER_TYPE_HI6421V700

#define smartstar_coul_err(fmt, args...) chg_err("[hi6421v700]" fmt, ##args)
#define smartstar_coul_dbg(fmt, args...) chg_dbg("[hi6421v700]" fmt, ##args)
#define smartstar_coul_inf(fmt, args...) chg_info("[hi6421v700]" fmt, ##args)
#define smartstar_coul_trace(fmt, args...) chg_trace("[hi6421v700]" fmt, ##args)

/* from kirin980 pmic_interface.h */
#define pmic_version0_addr(base)               ((base) + (0x0000UL))
#define pmic_version4_addr(base)               ((base) + (0x0004UL))
#define pmic_otp0_58_w_addr(base)              ((base) + (0x0232UL))
#define pmic_otp0_59_w_addr(base)              ((base) + (0x0233UL))
#define pmic_clj_ctrl_reg_addr(base)           ((base) + (0x4003UL))
#define pmic_clj_ctrl_regs2_addr(base)         ((base) + (0x4004UL))
#define pmic_cl_out0_addr(base)                ((base) + (0x400DUL))
#define pmic_cl_in0_addr(base)                 ((base) + (0x4012UL))
#define pmic_chg_timer0_addr(base)             ((base) + (0x4017UL))
#define pmic_load_timer0_addr(base)            ((base) + (0x401BUL))
#define pmic_offset_voltage0_addr(base)        ((base) + (0x403DUL))
#define pmic_ocv_voltage0_addr(base)           ((base) + (0x4040UL))
#define pmic_ocv_current0_addr(base)           ((base) + (0x4043UL))
#define pmic_offset_current_mod_0_addr(base)   ((base) + (0x402DUL))
#define pmic_offset_voltage_mod_0_addr(base)   ((base) + (0x4030UL))
#define pmic_state_test_addr(base)             ((base) + (0x4033UL))
#define pmic_current_0_addr(base)              ((base) + (0x4034UL))
#define pmic_v_out_0_addr(base)                ((base) + (0x4037UL))
#define pmic_offset_current0_addr(base)        ((base) + (0x403AUL))
#define pmic_rtc_pwrdown_timer0_addr(base)     ((base) + (0x6014UL))
#define pmic_rtc_pwrup_timer0_addr(base)       ((base) + (0x6010UL))
#define pmic_hrst_reg0_addr(base)              ((base) + (0x02F6UL))
#define pmic_hrst_reg1_addr(base)              ((base) + (0x02F7UL))
#define pmic_hrst_reg4_addr(base)              ((base) + (0x02FAUL))
#define pmic_hrst_reg5_addr(base)              ((base) + (0x02FBUL))
#define pmic_hrst_reg7_addr(base)              ((base) + (0x02FDUL))
#define pmic_hrst_reg8_addr(base)              ((base) + (0x02FEUL))
#define pmic_np_record2_addr(base)             ((base) + (0x02CEUL))
#define pmic_clj_debug1_addr(base)             ((base) + (0x416CUL))

#define HI6XXX_VOL_OFFSET_B_ADDR pmic_otp0_59_w_addr(0)
#define HI6XXX_VOL_OFFSET_A_ADDR_0 pmic_otp0_59_w_addr(0)
#define HI6XXX_VOL_OFFSET_A_ADDR_1 pmic_otp0_58_w_addr(0)
#define HI6XXX_RTC_PWRDOWN_TIMER pmic_rtc_pwrdown_timer0_addr(0)
#define HI6XXX_RTC_PWRON_TIMER pmic_rtc_pwrup_timer0_addr(0)
#define HI6XXX_CURRENT pmic_current_0_addr(0)
#define HI6XXX_V_OUT pmic_v_out_0_addr(0)
#define HI6XXX_COUL_CTRL_REG pmic_clj_ctrl_reg_addr(0)
#define COUL_CALI_ENABLE BIT(7)
#define HI6XXX_CLJ_CTRL pmic_clj_ctrl_regs2_addr(0)
#define HI6XXX_CL_OUT_BASE pmic_cl_out0_addr(0)
#define HI6XXX_CL_IN_BASE pmic_cl_in0_addr(0)
#define HI6XXX_CHG_TIMER_BASE pmic_chg_timer0_addr(0)
#define HI6XXX_LOAD_TIMER_BASE pmic_load_timer0_addr(0)
#define HI6XXX_OFFSET_CURRENT pmic_offset_current0_addr(0)
#define HI6XXX_OFFSET_VOLTAGE pmic_offset_voltage0_addr(0)
#define HI6XXX_OCV_VOLTAGE_BASE pmic_ocv_voltage0_addr(0)
#define HI6XXX_OCV_CURRENT_BASE pmic_ocv_current0_addr(0)
#define HI6XXX_DEBUG1_REG pmic_clj_debug1_addr(0)

#define HI6XXX_COUL_STATE_REG pmic_state_test_addr(0)
#define HI6XXX_OFFSET_CUR_MODIFY_BASE pmic_offset_current_mod_0_addr(0)
#define HI6XXX_OFFSET_VOL_MODIFY_BASE pmic_offset_voltage_mod_0_addr(0)

#define PD_OCV_I_ONOFF BIT(0)

/* HRST_REG0 */
#define HI6XXX_BATTERY_MOVE_ADDR pmic_hrst_reg0_addr(0)
#define BATTERY_MOVE_MAGIC_NUM 0xc3
#define BATTERY_PLUGOUT_SHUTDOWN_MAGIC_NUM 0x18

/* HRST_REG1 */
#define HI6XXX_NV_SAVE_SUCCESS pmic_hrst_reg1_addr(0) /* use bit 0 */
#define HI6XXX_NV_READ_SUCCESS pmic_hrst_reg1_addr(0) /* use bit 1 */
#define HI6XXX_PD_BY_OCV_WRONG pmic_hrst_reg1_addr(0) /* use bit 2 */
#define HI6XXX_DELTA_RC_SCENE pmic_hrst_reg1_addr(0) /* usb bit 3 */
#define HI6XXX_COUL_TEMP_PROTECT pmic_hrst_reg1_addr(0) /* use bit 4 */
#define HI6XXX_OCV_CHOOSE pmic_hrst_reg1_addr(0) /* use bit5 */
#define USE_SAVED_OCV_FLAG BIT(5)
#define TEMP_PROTECT_BITMASK BIT(4)
#define DELTA_RC_SCENE_BITMASK BIT(3)
#define PD_BY_OCV_WRONG_BIT BIT(2)
#define NV_READ_BITMASK BIT(1)
#define NV_SAVE_BITMASK BIT(0)

/* HRST_REG7~8 */
#define HI6XXX_SAVE_OCV_ADDR pmic_hrst_reg7_addr(0) /* OCV saved use 2bytes */
#define HI6XXX_SAVE_OCV_RESERVED pmic_hrst_reg8_addr(0)

#define HI6XXX_SAVE_OCV_TEMP_ADDR                                              \
	pmic_hrst_reg4_addr(0) /* OCV TEMP saved use 2bytes */
#define HI6XXX_SAVE_OCV_TEMP_RESERVED pmic_hrst_reg5_addr(0)

/* SMPL and battery move */
#define HI6XXX_BATTERY_QUICK_MOVE pmic_np_record2_addr(0)
#define BATTERY_MOVED_FLAG BIT(2)
#define SMPL_HAPPENED_FLAG BIT(3)

/* chip id and version */
#define HI6XXX_COUL_VERSION_ADDR pmic_version4_addr(0)
#define HI6XXX_COUL_CHIP_ID_ADDR pmic_version0_addr(0)
#define CHIP_ID_SIZE 4

/* reg num and shift */
#define CC_REG_NUM 5
#define VOL_CUR_REG_NUM 3
#define OCV_REG_TO_VAL_SHIFT 8
#define COUL_SAMPLE_MS 250

/* coul working state */
#define COUL_WORKING 0x5
#define COUL_CALI_ING 0x4

/* vol offset a/b value */
#define VOL_OFFSET_A_STEP 39
#define VOL_OFFSET_B_STEP 78125
#define VOL_OFFSET_A_BASE 990000
#define VOL_OFFSET_B_BASE (-5000000)
#define VOL_OFFSET_B_VALID_MASK 0xFE
#define VOL_OFFSET_A_HIGH_VALID_MASK 0x1FE
#define VOL_OFFSET_A_LOW_VALID_MASK 0x001
#define VOL_OFFSET_A_VALID_MASK 0x1FF

#endif
