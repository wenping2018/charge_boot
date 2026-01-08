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

#include "hisi_hi6xxx_coul.h"
#include <fdrv_timer.h>
#include "charge.h"
#include "coulometer.h"
#include "nv_id_drv.h"
#include "nv_stru_drv.h"

#define VBAT_TOO_LOW_VAL 31980
#define OCV_RIGHT_LOW 100
#define OCV_RIGHT_HIGH 4500
#define VBAT_RIGHT_LOW 50
#define VBAT_RIGHT_HIGH 4500
#define MAX_DIFF_OCV_VBAT 1000
#define OCV_MIN_VALUE 2000
#define OCV_MAX_VALUE 4500
#define MAX_READ_TEMP_NUM 3
#define TIME_REG_NUM 4
#define SINGLE_REG_NUM 1
#define DEFAULT_REGS_NUM 2
#define UA_TO_MA 1000
#define UV_TO_MV 1000
#define PERMILLAGE 1000
#define UDELAY_TIME 110
#define COUL_CTRL_ONOFF_SHIFT 3
#define COUL_CTRL_ONOFF_MASK (1 << COUL_CTRL_ONOFF_SHIFT)
#define PMU_OCV_INVALID_COUL_SAMPLE_TIME (COUL_SAMPLE_MS * 12)
#define is_ocv_value_normal(ocv) \
	(((ocv) >= OCV_MIN_VALUE) && ((ocv) < OCV_MAX_VALUE))
#define TENTH 10

static bool ocv_or_vol_wrong(void);
static s32 use_calc_ocv(void);
static u32 hi6xxx_get_battery_voltage(void);
static s32 hi6xxx_get_batt_current(void);

static struct chg_coulometer *this_coul;
static s32 r_pcb = DEFAULT_RPCB;
static COUL_CALI_NV_TYPE coul_nv;
static s32 r_coul_mohm = R_COUL_MOHM;
static s32 c_offset_a = DEFAULT_C_OFF_A;

static u8 pmu_reg_read(u32 reg_addr)
{
	s32 err;
	u32 val = 0;

	err = platform_pmu_reg_read(reg_addr, &val);
	if (err != 0)
		smartstar_coul_err("err %d", err);
	/* 有效数据为一个字节，其他字节为无效数据 */
	smartstar_coul_dbg("reg_addr 0x%x, val 0x%x", reg_addr, val);
	return (u8)val;
}

static s32 pmu_reg_write(u32 reg_addr, u32 val)
{
	s32 err;

	err = platform_pmu_reg_write(reg_addr, val);
	if (err != 0) {
		smartstar_coul_err("err %d", err);
		return err;
	}
	smartstar_coul_dbg("reg_addr 0x%x, val 0x%x", reg_addr, val);

	return 0;
}

static s32 pmu_recv_data(u32 reg_addr, u8 *buffer, s32 len)
{
	s32 i;

	if (!buffer)
		return ERROR;

	for (i = 0; i < len; i++) {
		*(buffer + i) = pmu_reg_read(reg_addr + i);
		smartstar_coul_dbg("read reg_addr[%d] 0x%x, val 0x%x", i,
				   (reg_addr + i), *(buffer + i));
	}

	return 0;
}

static s32 pmu_send_data(u32 reg_addr, u8 *buffer, s32 len)
{
	s32 i;
	s32 ret = 0;

	if (!buffer)
		return ERROR;

	for (i = 0; i < len; i++) {
		ret = platform_pmu_reg_write((reg_addr + i), *(buffer + i));
		if (ret != 0)
			smartstar_coul_err("err %d", ret);

		smartstar_coul_dbg("reg_addr[%d] 0x%x, val 0x%x", i,
				   (reg_addr + i), *(buffer + i));
	}
	return ret;
}

void pmu_reg_mask_write(u16 reg, u8 mask, u8 shift, u8 value)
{
	u8 reg_val;

	reg_val = pmu_reg_read(reg);

	reg_val &= ~mask;
	reg_val |= ((value << shift) & mask);

	pmu_reg_write(reg, reg_val);
}

/* 清除电量寄存器 */
static void clear_cc_register(void)
{
	s64 ccregval = 0;

	udelay(UDELAY_TIME); /* 读写之前延时110us，避免频繁读写失败 */
	(void)smartstar_regs_write(HI6XXX_CL_IN_BASE, &ccregval, CC_REG_NUM);
	(void)smartstar_regs_write(HI6XXX_CL_OUT_BASE, &ccregval, CC_REG_NUM);
}

/* 清除累计电量时间的寄存器 */
static void clear_coul_time(void)
{
	s32 cl_time = 0;

	udelay(UDELAY_TIME); /* 读写之前延时110us，避免频繁读写失败 */
	(void)smartstar_regs_write(HI6XXX_CHG_TIMER_BASE, &cl_time,
				   TIME_REG_NUM);
	(void)smartstar_regs_write(HI6XXX_LOAD_TIMER_BASE, &cl_time,
				   TIME_REG_NUM);
}

static s32 hi6xxx_coul_convert_ocv_regval2uv(s16 reg)
{
	u16 reg_val;

	reg_val = (u16)reg;
	if (reg_val & INVALID_TO_UPDATE_FCC)
		reg_val &= (~INVALID_TO_UPDATE_FCC);

#if defined(FASTBOOT_COUL_HI6421V600) || defined(FASTBOOT_COUL_HI6555V200)
	s64 temp;
	/*
	 * 1 bit = 225.1196 uv = 4.8/21322 V = 4.8/21322 * 1000 * 1000 uV
	 *       = 24 * 1000 * 100/ 10661 uV
	 */
	temp = (s64)((s64)(reg_val) * (s64)(24 * 1000 * 100));

	temp = temp / 10661;

	temp = (s64)(coul_nv.v_offset_a) * temp;
	temp = temp / 1000000;
	temp += coul_nv.v_offset_b;
#elif defined(FASTBOOT_COUL_HI6559V200)
	u32 temp;
	/*
	 * 1 bit = 225.1196 uv = 4.8/21322 V = 4.8/21322 * 1000 * 1000 uV
	 *       = 24 * 1000 * 100/ 10661 uV
	 */
	temp = (u32)((u32)(reg_val) * (u32)(24 * 100));
	temp = temp / 10661;

	/*
	 * boot和kernel共用NV0xd119,boot阶段使用32位计算,要以mv计算，
	 * 故这里给v_offset_a和v_offset_b除以1000
	 */
	temp = (u32)(coul_nv.v_offset_a / 1000) * temp;
	temp = temp / 1000;
	temp += coul_nv.v_offset_b / 1000;
	temp = temp * UV_TO_MV; /* mv转换成uv */
#else
	s64 temp;
	/*
	 * code(15bit) * 1.3 * 5 *a / 2^15 + b
	 *  = code * 13 *a / 2^16 + b (a = 1000000, b = 0)
	 *  1bit = 198.364 uV (High 16bit)
	 */
	temp = (s64)reg_val * 13;
	temp = temp * (s64)(coul_nv.v_offset_a);
	temp = temp / 65536;
	temp += coul_nv.v_offset_b;
#endif
	return (s32)temp;
}

static s32 hi6xxx_coul_convert_ocv_regval2ua(s16 reg_val)
{
	s32 ret;
#if defined(FASTBOOT_COUL_HI6421V600) || defined(FASTBOOT_COUL_HI6555V200)
	s64 temp;

	/*
	 * 10 mohm resistance: 1 bit = 5/10661 A = 5*1000*1000 / 10661 uA
	 * 20 mohm resistance: 1 bit = 10 mohm / 2
	 * 30 mohm resistance: 1 bit = 10 mohm / 3
	 * high bit = 1 is in, 0 is out
	 */
	ret = (s32)reg_val;
	temp = (s64)ret * 1000 * 5;
	temp = temp / 10661;
	ret = 10 * temp / r_coul_mohm;
	temp = (s64)(coul_nv.c_offset_a) * (s64)ret;
	ret = temp / 1000000;
	ret += coul_nv.c_offset_b;
#elif defined(FASTBOOT_COUL_HI6559V200)
	s32 temp;
	/*
	 * 10 mohm resistance: 1 bit = 5/10661 A = 5*1000*1000 / 10661 uA
	 * 20 mohm resistance: 1 bit = 10 mohm / 2
	 * 30 mohm resistance: 1 bit = 10 mohm / 3
	 * high bit = 1 is in, 0 is out
	 */
	ret = (s32)reg_val;
	temp = ret * 1000 * 5;
	temp = temp / 10661;
	ret = 10 * temp / r_coul_mohm;
	/*
	 * boot和kernel共用NV0xd119,boot阶段使用32位计算,要以mv计算，
	 * 故这里给c_offset_a和c_offset_b除以1000
	 */
	temp = (s32)(coul_nv.c_offset_a / 1000) * (s32)ret;
	ret = temp / 1000;
	ret += coul_nv.c_offset_b / 1000;
	ret = ret * UA_TO_MA; /* ma转换成ua */
#else
	s64 temp;
	s64 reg;

	/*
	 * 6421V700:电流公式:
	 * = code * / 2^(n-1) * 1.3 * (1000/10) * (1000/Rsense)
	 * = code *130000 / Rsense / 2^(n-1)
	 * if Rsense in mohm, Current in mA
	 * if Rsense in uohm, Current in uA
	 * high bit = 1 is in, 0 is out
	 */
	reg = (s64)reg_val;
	temp = (s64)reg * (s64)130000;
	temp = temp / r_coul_mohm;
	temp = temp * 1000;
	temp = temp / 32768; /* 2^(16-1) */
	temp = (s64)(coul_nv.c_offset_a) * temp;
	ret = temp / 1000000;
	ret += coul_nv.c_offset_b;
#if defined(FASTBOOT_COUL_HI641V700) || defined(FASTBOOT_COUL_HI6559V200)
#else
	ret = ret / 2;
#endif
#endif
	return ret;
}

static s32 get_voltage_uv(void)
{
	u32 val = 0;
	s32 volt_uv;
	s16 tmp;

	smartstar_regs_read(HI6XXX_V_OUT, &val, VOL_CUR_REG_NUM);

	tmp = (s16)(val >> OCV_REG_TO_VAL_SHIFT);

	volt_uv = hi6xxx_coul_convert_ocv_regval2uv(tmp);
	if (volt_uv <= 0)
		smartstar_coul_err("voltage wrong, reg_val 0x%x, vol %duv",
				   val, volt_uv);
	smartstar_coul_dbg("reg 0x%x, tmp 0x%x, volt_uv %d", val, tmp, volt_uv);

	return volt_uv;
}

static s32 get_current_ua(void)
{
	u32 val = 0;
	s32 cur_ua;
	s16 tmp;

	smartstar_regs_read(HI6XXX_CURRENT, &val, VOL_CUR_REG_NUM);

	tmp = (s16)(val >> OCV_REG_TO_VAL_SHIFT);
	cur_ua = hi6xxx_coul_convert_ocv_regval2ua(tmp);

	smartstar_coul_dbg("val 0x%x, tmp 0x%x, cur_ua %d", val, tmp, cur_ua);
	return cur_ua;
}

/* 从库仑计获取电压和电流信息 */
static void get_simultaneous_batt_volt_and_current(s32 *ibat_ma, s32 *vbat_mv)
{
	s32 vol[MAX_READ_TEMP_NUM] = {0};
	s32 cur[MAX_READ_TEMP_NUM] = {0};
	s32 i;

	for (i = 0; i < MAX_READ_TEMP_NUM; i++) {
		vol[i] = get_voltage_uv() / UV_TO_MV;
		cur[i] = get_current_ua() / UA_TO_MA;
	}

	/* 默认最后一次生效，如果前两次采样值相同，使用前两次采样结果 */
	if (vol[0] == vol[1] && cur[0] == cur[1]) {
		*ibat_ma = cur[0];
		*vbat_mv = vol[0];
	} else {
		*ibat_ma = cur[2];
		*vbat_mv = vol[2];
	}

	/* ibat单位是mA,r_pcb单位是微欧姆，计算成mV进行单位转换 */
	*vbat_mv += (*ibat_ma) * r_pcb / PERMILLAGE / PERMILLAGE;
	smartstar_coul_inf("ibat_ma %d, vbat_mv %d", *ibat_ma, *vbat_mv);
}

/* 获取关机时间 */
static u32 get_shutdown_time(void)
{
	u32 shutdown_timer;
	u32 begin_timer = 0;
	u32 end_timer = 0;

	(void)smartstar_regs_read(HI6XXX_RTC_PWRDOWN_TIMER, &end_timer,
				  TIME_REG_NUM);
	(void)smartstar_regs_read(HI6XXX_RTC_PWRON_TIMER, &begin_timer,
				  TIME_REG_NUM);

	if (begin_timer < end_timer) {
		smartstar_coul_err("Power down time is later than up time");
		shutdown_timer = 0;
	} else {
		shutdown_timer = begin_timer - end_timer;
	}
	smartstar_coul_inf("begin_time = %d, end_time = %d",
			   (s32)begin_timer, (s32)end_timer);

	return shutdown_timer;
}

/* 打印库仑计电流流入流出时间 */
static void show_coul_time_reg(void)
{
	u32 in_time = 0;
	u32 out_time = 0;

	(void)smartstar_regs_read(HI6XXX_CHG_TIMER_BASE, &in_time,
				  TIME_REG_NUM);
	(void)smartstar_regs_read(HI6XXX_LOAD_TIMER_BASE, &out_time,
				  TIME_REG_NUM);
	smartstar_coul_inf("in_time 0x%x, out_time 0x%x", in_time, out_time);
}

/* 打印库仑计电量信息 */
static void show_cc_reg(void)
{
	s64 cc_in = 0;
	s64 cc_out = 0;

	(void)smartstar_regs_read(HI6XXX_CL_IN_BASE, &cc_in, CC_REG_NUM);
	(void)smartstar_regs_read(HI6XXX_CL_OUT_BASE, &cc_out, CC_REG_NUM);
	smartstar_coul_inf("in_reg 0x%llx, out_reg 0x%llx", cc_in, cc_out);
}

static s32 coul_is_battery_moved(void)
{
	u8 val;

	val = smartstar_reg_read(HI6XXX_BATTERY_MOVE_ADDR);
	smartstar_coul_inf("val = %d", val);
	if ((val == BATTERY_MOVE_MAGIC_NUM) ||
	    (val == BATTERY_MOVE_MAGIC_NUM + 1)) {
		smartstar_coul_trace("Battey not moved");
		return 0;
	}
	smartstar_coul_trace("Battey moved");
	return 1; /* 1 移除过 */
}

static void set_battery_move_magic(s32 move_flag)
{
	u8 val;

	if (!move_flag)
		val = BATTERY_PLUGOUT_SHUTDOWN_MAGIC_NUM;
	else
		val = BATTERY_MOVE_MAGIC_NUM + 1;

	smartstar_coul_inf("val = %d", (s8)val);

	smartstar_reg_write(HI6XXX_BATTERY_MOVE_ADDR, val);
}

/* 电池是否移除过 */
static s32 is_battery_moved(void)
{
	s32 moved;

	moved = coul_is_battery_moved();
	smartstar_coul_inf("moved %d", moved);
	if (moved)
		set_battery_move_magic(1);
	return moved;
}

/* kernel首次满电不触发FCC自学习 */
static void mark_ocv_cannot_refresh_fcc(void)
{
	u16 ocvreg = 0;

	(void)smartstar_regs_read(HI6XXX_SAVE_OCV_ADDR, &ocvreg,
				  DEFAULT_REGS_NUM);
	ocvreg = ocvreg | INVALID_TO_UPDATE_FCC;
	smartstar_coul_inf("ocvreg = 0x%x", ocvreg);
	(void)smartstar_regs_write(HI6XXX_SAVE_OCV_ADDR, &ocvreg,
				   DEFAULT_REGS_NUM);
}

static s32 get_coul_nv_save_flag(void)
{
	u8 val;

	val = smartstar_reg_read(HI6XXX_NV_SAVE_SUCCESS);
	if ((val & NV_SAVE_BITMASK) != NV_SAVE_BITMASK)
		return NV_SAVE_FAIL;
	return NV_SAVE_SUCCESS;
}

static void set_coul_nv_read_flag(s32 nv_read_flag)
{
	u8 val;

	val = smartstar_reg_read(HI6XXX_NV_READ_SUCCESS);
	udelay(UDELAY_TIME); /* NV读写状态寄存器读写之间间隔110us */
	if (nv_read_flag) {
		val |= NV_READ_BITMASK;
		smartstar_coul_inf("val = 0x%x", val);
		(void)smartstar_regs_write(HI6XXX_NV_READ_SUCCESS, &val,
					   SINGLE_REG_NUM);
	} else {
		val &= (u8)(~NV_SAVE_BITMASK);
		smartstar_coul_inf("val = 0x%x", val);
		(void)smartstar_regs_write(HI6XXX_NV_READ_SUCCESS, &val,
					   SINGLE_REG_NUM);
	}
}

static u32 hi6xxx_coul_get_ocv(void)
{
	u16 ocvreg = 0;
	s32 ocv;

	smartstar_regs_read(HI6XXX_SAVE_OCV_ADDR, &ocvreg, DEFAULT_REGS_NUM);

	if (ocvreg & INVALID_TO_UPDATE_FCC)
		ocvreg = ocvreg & (~INVALID_TO_UPDATE_FCC);
	ocv = hi6xxx_coul_convert_ocv_regval2uv(ocvreg);
	smartstar_coul_inf("ocv = %d, ocvreg = 0x%x", ocv, ocvreg);
	return ocv;
}

static s32 is_saved_ocv_valid(void)
{
	s32 ocv;

	if (get_coul_nv_save_flag() == NV_SAVE_FAIL)
		smartstar_coul_inf("kernel save coul nv not success!");

	ocv = hi6xxx_coul_get_ocv() / UV_TO_MV;
	if (!is_ocv_value_normal(ocv))
		return 0;
	/* 1 有效 */
	return 1;
}

static u32 hi6xxx_coul_get_on_ocv_vol_uv(void)
{
	u32 reg_val = 0;
	u32 offset_val = 0;
	s32 voltage;
	s16 tmp;

	smartstar_regs_read(HI6XXX_OCV_VOLTAGE_BASE, &reg_val,
			    VOL_CUR_REG_NUM);
	smartstar_regs_read(HI6XXX_OFFSET_VOLTAGE, &offset_val,
			    VOL_CUR_REG_NUM);
	tmp = (s16)(reg_val >> OCV_REG_TO_VAL_SHIFT) -
		(s16)(offset_val >> OCV_REG_TO_VAL_SHIFT);

	voltage = hi6xxx_coul_convert_ocv_regval2uv(tmp);
	smartstar_coul_inf("reg_val 0x%x, offset_val 0x%x, tmp %d, volt %d",
			   reg_val, offset_val, tmp, voltage);
	return voltage;
}

/* PMU OCV快照电压信息 */
static s32 get_pmu_ocv_volt(void)
{
	s32 ocv;

	ocv = hi6xxx_coul_get_on_ocv_vol_uv();
	ocv = ocv / UV_TO_MV;
	return ocv;
}

static void show_saved_ocv_time_cc(void)
{
	s32 ocv;

	ocv = hi6xxx_coul_get_ocv();
	smartstar_coul_trace("saved ocv %d uv", ocv);
	ocv = get_pmu_ocv_volt();
	smartstar_coul_trace("pmu ocv %d mv", ocv);
	show_coul_time_reg();
	show_cc_reg();
}

static u32 hi6xxx_coul_get_on_ocv_current_ua(void)
{
	u32 reg_val = 0;
	u32 offset_val = 0;
	s32 cur;
	s32 cur_offset;

	smartstar_regs_read(HI6XXX_OCV_CURRENT_BASE, &reg_val, VOL_CUR_REG_NUM);
	smartstar_regs_read(HI6XXX_OFFSET_CURRENT, &offset_val,
			    VOL_CUR_REG_NUM);

	cur = hi6xxx_coul_convert_ocv_regval2ua(
		(s16)(reg_val >> OCV_REG_TO_VAL_SHIFT));
	cur_offset = hi6xxx_coul_convert_ocv_regval2ua(
		(s16)(offset_val >> OCV_REG_TO_VAL_SHIFT));
	cur -= cur_offset;

	smartstar_coul_inf("reg_val = 0x%x, offset_val = 0x%x, cur = %d", reg_val,
			   offset_val, cur);
	return cur;
}

/* PMU OCV快照电流信息 */
static s32 get_pmu_ocv_current(void)
{
	s32 cur;

	cur = hi6xxx_coul_get_on_ocv_current_ua();
	cur = cur / UA_TO_MA;
	return cur;
}

static s32 get_pmu_ocv(void)
{
	s32 ocv;
	s32 cur;
	s32 charger_state;
	s32 r_batt;

	ocv = get_pmu_ocv_volt();
	cur = get_pmu_ocv_current();
	smartstar_coul_inf("before adjust OCV %d mV, cur %dmA", ocv, cur);

	if (!ocv_or_vol_wrong() && (ocv < OCV_MIN_VALUE)) {
		use_calc_ocv();
		return 0;
	}

	charger_state = chip_is_charger_present();
	if (!charger_state) {
		/* 按键开机，虚低要向上补偿 */
		r_batt = DEFAULT_BATTERY_OHMIC_RESISTANCE;
		/* r_pcb是微欧姆，转换成毫欧姆，cur是微安，转换成毫安 */
		ocv += (cur * ((r_pcb / PERMILLAGE) + r_batt) / UV_TO_MV);
	} else {
		/* 外电源触发开机，默认充电芯片不充电，不需要补偿 */
		smartstar_coul_inf("pmu OCV %dmv by usb", ocv);
	}
	smartstar_coul_inf("OCV after adjust %d mV", ocv);
	return ocv;
}

static void hi6xxx_coul_save_ocv_temp(s16 ocv_temp)
{
	smartstar_regs_write(HI6XXX_SAVE_OCV_TEMP_ADDR, &ocv_temp,
			     DEFAULT_REGS_NUM);
	smartstar_coul_inf("ocv_temp = %d", ocv_temp);
}

static u16 hi6xxx_coul_convert_ocv_uv2regval(s32 uv_val)
{
	u16 ret;
#if defined(FASTBOOT_COUL_HI6559V200)
	u32 temp;
	/*
	 * 1 bit = 225.1196 uv = 4.8/21322 V
	 *       = 4.8/21322 * 1000 * 1000 uV
	 *       =10661 /  24 * 1000 * 100 uV
	 */
	temp = uv_val / UA_TO_MA; /* ua转换成ma */
	temp = temp - coul_nv.v_offset_b / 1000;
	temp = temp * 1000;
	/*
	 * boot和kernel共用NV0xd119,boot阶段使用32位计算,要以mv计算，
	 * 故这里给v_offset_a和v_offset_b除以1000
	 */
	temp = temp / (coul_nv.v_offset_a / 1000);

	temp = (u32)(temp * (u32)10661);
	temp = temp / 2400;
#else
	s64 temp;

	/*
	 * 公式:uv_val = code(15bit) * 1.3 * 5 *a / 2^15 + b
	 * = code * 13 *a / 2^16 + b
	 */
	temp = (s64)(uv_val - coul_nv.v_offset_b) * 65536;
	temp = temp / 13;
	temp = temp / (coul_nv.v_offset_a);
#endif
	ret = (u16)temp;
	return ret;
}

static void hi6xxx_coul_save_ocv(s32 ocv, s32 invalid_fcc_up_flag)
{
	u16 ocvreg = hi6xxx_coul_convert_ocv_uv2regval(ocv);

	if (invalid_fcc_up_flag)
		ocvreg |= INVALID_TO_UPDATE_FCC;

	smartstar_regs_write(HI6XXX_SAVE_OCV_ADDR, &ocvreg, DEFAULT_REGS_NUM);
	smartstar_coul_inf("ocv %d, flag %d, reg 0x%x", ocv,
			   invalid_fcc_up_flag, ocvreg);
}

static s32 save_pmu_ocv(void)
{
	s32 ocv;
	s32 tbatt;

	ocv = get_pmu_ocv();
	if (ocv == 0)
		return 0;
	hi6xxx_coul_save_ocv(ocv * UV_TO_MV, 0);

	tbatt = chg_get_batt_temperature();
	hi6xxx_coul_save_ocv_temp((s16)tbatt * TENTH);

	return 0;
}

/* PMU OCV快照电流信息 */
static s32 save_calc_ocv(void)
{
	s32 vbatt_mv;
	s32 ibatt_ma;
	s32 rbatt;
	s32 tbatt;

	vbatt_mv = hi6xxx_get_battery_voltage();
	ibatt_ma = hi6xxx_get_batt_current();
	rbatt = DEFAULT_BATTERY_OHMIC_RESISTANCE;
	/* r_pcb是微欧姆，转换成毫欧姆，cur是微安，转换成毫安 */
	vbatt_mv += ((ibatt_ma * ((r_pcb / PERMILLAGE) + rbatt)) / UV_TO_MV);
	smartstar_coul_trace("vbatt_mv %d, ibatt_ma %d", vbatt_mv, ibatt_ma);
	hi6xxx_coul_save_ocv(vbatt_mv * UV_TO_MV, 0);

	tbatt = chg_get_batt_temperature();
	hi6xxx_coul_save_ocv_temp((s16)tbatt * TENTH);
	return 0;
}

static void set_saved_ocv_flag(void)
{
	u8 reg_val = 0;

	(void)smartstar_regs_read(HI6XXX_OCV_CHOOSE, &reg_val, SINGLE_REG_NUM);
	reg_val |= USE_SAVED_OCV_FLAG;
	(void)smartstar_regs_write(HI6XXX_OCV_CHOOSE, &reg_val, SINGLE_REG_NUM);
	smartstar_coul_inf("reg_val 0x%x", reg_val);
}

static void set_pmu_ocv_flag(void)
{
	u8 reg_val = 0;

	(void)smartstar_regs_read(HI6XXX_OCV_CHOOSE, &reg_val, SINGLE_REG_NUM);
	reg_val &= ~USE_SAVED_OCV_FLAG;
	(void)smartstar_regs_write(HI6XXX_OCV_CHOOSE, &reg_val, SINGLE_REG_NUM);
	smartstar_coul_inf("reg_val 0x%x", reg_val);
}

static s32 use_pmu_ocv(void)
{
	clear_cc_register();
	clear_coul_time();
	set_pmu_ocv_flag();
	return save_pmu_ocv();
}

/* 使用计算的OCV，和手机实现不一致 */
static s32 use_calc_ocv(void)
{
	clear_cc_register();
	clear_coul_time();
	/* 当PMU OCV不生效时，使用计算的OCV，也保存在PMU OCV寄存器中 */
	set_pmu_ocv_flag();
	if (save_calc_ocv())
		smartstar_coul_inf("ignore smartstar coul nv error!");
	return 0;
}

static s32 use_saved_ocv(void)
{
	s32 ret;

	if (is_saved_ocv_valid()) {
		set_saved_ocv_flag();
		return 0;
	}
	smartstar_coul_trace("save ocv is invalid, use pmu ocv");
	ret = use_pmu_ocv();
	if (ret)
		smartstar_coul_err("use pmu ocv error");
	mark_ocv_cannot_refresh_fcc();
	return 0;
}

static void clear_delta_rc_ignore_flag(void)
{
	u8 use_delta_rc = 0;

	(void)smartstar_regs_read(HI6XXX_DELTA_RC_SCENE, &use_delta_rc,
				  SINGLE_REG_NUM);
	use_delta_rc &= ~DELTA_RC_SCENE_BITMASK;
	(void)smartstar_regs_write(HI6XXX_DELTA_RC_SCENE, &use_delta_rc,
				   SINGLE_REG_NUM);
	smartstar_coul_inf("use_delta_rc 0x%x", use_delta_rc);
}

static void set_delta_rc_ignore_flag(void)
{
	u8 use_delta_rc_flag = 0;

	(void)smartstar_regs_read(HI6XXX_DELTA_RC_SCENE, &use_delta_rc_flag,
				  SINGLE_REG_NUM);
	use_delta_rc_flag |= DELTA_RC_SCENE_BITMASK;
	(void)smartstar_regs_write(HI6XXX_DELTA_RC_SCENE, &use_delta_rc_flag,
				   SINGLE_REG_NUM);
	smartstar_coul_inf("use_delta_rc 0x%x", use_delta_rc_flag);
}

/* 电量密集区域OCV采集误差会导致电量不一致，默认使用saved OCV */
static bool is_in_capacity_dense_area(s32 ocv_mv)
{
#if defined(FASTBOOT_COUL_HI6555V200)
	smartstar_coul_inf("not support dense area check, pmu ocv can update!");
	return false;
#else
	if ((ocv_mv < DENSE_AREA_3200) ||
	    (ocv_mv > DENSE_AREA_3670 && ocv_mv < DENSE_AREA_3700) ||
	    (ocv_mv > DENSE_AREA_3720 && ocv_mv < DENSE_AREA_3810)) {
		smartstar_coul_inf("in dense area, not allow ocv update!");
		return true;
	}
	return false;
#endif
}

void get_initial_ocv(void)
{
	s32 error = 0;
	s32 charger_state;
	s32 new_battery;
	u32 shutdown_time;
	s32 ocv;
	s32 tbatt;

	clear_delta_rc_ignore_flag();
	shutdown_time = get_shutdown_time();
	new_battery = is_battery_moved();
	charger_state = chip_is_charger_present();
	smartstar_coul_trace("new_battery %d, charger_state %d, pd_time %d",
			     new_battery, charger_state, (s32)shutdown_time);
	if (new_battery) {
		smartstar_coul_trace("new bat,use pmu ocv");
		error = use_pmu_ocv();
		if (shutdown_time < OCV_VALID_TIME)
			mark_ocv_cannot_refresh_fcc();
		goto exit;
	}
	tbatt = chg_get_batt_temperature();
	smartstar_coul_trace("temp[%d]", tbatt);
	if (tbatt <=  TEMP_OCV_ALLOW_CLEAR) {
		/* 低温kernel计算方法错误，默认使用saved OCV */
		smartstar_coul_trace("temp[%d] < 5,use saved ocv!", tbatt);
		set_delta_rc_ignore_flag();
		error = use_saved_ocv();
		goto exit;
	}

	if (shutdown_time > SAVED_OCV_VALID_TIME) {
		smartstar_coul_inf("shutdown over %dS!", SAVED_OCV_VALID_TIME);
		ocv = get_pmu_ocv();
		if (ocv && is_in_capacity_dense_area(ocv) == false) {
			error = use_pmu_ocv();
		} else {
			set_delta_rc_ignore_flag();
			error = use_saved_ocv();
		}
	} else {
		smartstar_coul_inf("use saved ocv");
		set_delta_rc_ignore_flag();
		error = use_saved_ocv();
	}
exit:
	if (error) {
		smartstar_coul_inf("all ocv wrong ,use pmu ocv");
		if (use_pmu_ocv() != 0)
			smartstar_coul_inf("all ocv_wrong!");
		mark_ocv_cannot_refresh_fcc();
	}
	show_saved_ocv_time_cc();
}

/* 判断coul是否处于自动校准状态，否则强制校准 */
static void hi6xxx_coul_cali_ctrl(void)
{
	u8 reg_val;

	reg_val = smartstar_reg_read(HI6XXX_COUL_STATE_REG);
	if (reg_val == COUL_CALI_ING) {
		smartstar_coul_inf("cali ing, don't do it again");
		return;
	}

	reg_val = smartstar_reg_read(HI6XXX_COUL_CTRL_REG);
	reg_val = reg_val | COUL_CALI_ENABLE;
	udelay(UDELAY_TIME); /* 延时110 us */
	smartstar_reg_write(HI6XXX_COUL_CTRL_REG, reg_val);
	smartstar_coul_inf("reg_val 0x%x", reg_val);
}

static s32 hi6xxx_coul_reset(void)
{
	hi6xxx_coul_cali_ctrl();

	return 0;
}

static bool ocv_or_vol_wrong(void)
{
	s32 vbat_mv;
	s32 difference;
	s32 ocv;

	ocv = get_pmu_ocv_volt();
	if ((ocv <= OCV_RIGHT_LOW) || (ocv >= OCV_RIGHT_HIGH)) {
		smartstar_coul_err("ocv error %d!", ocv);
		return true;
	}

	vbat_mv = hi6xxx_get_battery_voltage();
	if ((vbat_mv <= VBAT_RIGHT_LOW) || (vbat_mv >= VBAT_RIGHT_HIGH)) {
		smartstar_coul_err("vbat_wrong, vbat_mv %d!", vbat_mv);
		return true;
	}

	difference = ocv - vbat_mv;
	smartstar_coul_trace("ocv %d, vbat_mv %d, difference %d!",
			     ocv, vbat_mv, difference);
	if (difference < 0)
		difference = -difference;
	if (difference >= MAX_DIFF_OCV_VBAT)
		return true;

	return false;
}

/* 对外接口，返回电池电压 */
static u32 hi6xxx_get_battery_voltage(void)
{
	s32 vol = 0;
	s32 cur = 0;

	get_simultaneous_batt_volt_and_current(&cur, &vol);
	return vol;
}

/* 对外接口，返回电池电流 */
static s32 hi6xxx_get_batt_current(void)
{
	s32 vol = 0;
	s32 cur = 0;

	get_simultaneous_batt_volt_and_current(&cur, &vol);
	return cur;
}

/* 电池过放情况下，PMU OCV不可用，电池涓充完成后需更新一次PMU OCV */
static void hi6xxx_update_pmu_ocv(s32 ocv)
{
	s32 tbatt;

	if (is_ocv_value_normal(ocv)) {
		smartstar_coul_inf("invalid ocv %d", ocv);
		return;
	}
	/* 当PMU OCV不生效时，使用计算的OCV，也保存在PMU OCV寄存器中 */
	set_pmu_ocv_flag();
	hi6xxx_coul_save_ocv(ocv * UV_TO_MV, 0);
	tbatt = chg_get_batt_temperature();
	hi6xxx_coul_save_ocv_temp((s16)tbatt * TENTH);
}

/* USB触发开机电池不在位的处理 */
static void hi6xxx_battery_plug_out(void)
{
	u16 regval = 0;

	/* 清除电池移除标志位 */
	smartstar_reg_write(HI6XXX_BATTERY_MOVE_ADDR, regval);
	/* 清除保存的OCV */
	smartstar_regs_write(HI6XXX_SAVE_OCV_ADDR, &regval, DEFAULT_REGS_NUM);
	smartstar_coul_inf("clear saved ocv and battery presence flag");
}

static void hi6xxx_coul_chip_init(void)
{
#if (defined(FASTBOOT_COUL_HI6421V700) || defined(FASTBOOT_COUL_HI6559V200))
	u8 val;

	val = PD_OCV_I_ONOFF;
	udelay(UDELAY_TIME); /* 延时110 us */
	(void)smartstar_reg_write(HI6XXX_CLJ_CTRL, val);
#endif
}

static struct coulometer_ops g_hi6xxx_coulometer_ops = {
	.get_battery_voltage	= hi6xxx_get_battery_voltage,
	.get_battery_current	= hi6xxx_get_batt_current,
	.coul_reset		= hi6xxx_coul_reset,
	.update_pmu_ocv		= hi6xxx_update_pmu_ocv,
	.battery_remove_handle	= hi6xxx_battery_plug_out,
};

static struct chg_coulometer g_hi6xxx_coul = {
	.name		= "hi6xxx_coul",
	.operations	= &g_hi6xxx_coulometer_ops,
};

static s32 hi6xxx_get_nv_info(void)
{
	s32 ret;

	ret = bsp_nvm_read(NV_ID_DRV_COUL_CALI, (u8 *)&coul_nv,
			   sizeof(COUL_CALI_NV_TYPE));
	if (ret) {
		smartstar_coul_err("read coul nv[%d] fail",
				   NV_ID_DRV_COUL_CALI);
		return ret;
	}
	smartstar_coul_trace("v_offset: a %d, b %d, c_offset: a %d, b %d",
			     (s32)coul_nv.v_offset_a, coul_nv.v_offset_b,
			     (s32)coul_nv.c_offset_a, coul_nv.c_offset_b);

	/* dts中配置了电流补偿值就用dts中的，dts没配置就用nv中的值 */
	if (c_offset_a == DEFAULT_C_OFF_A)
		return 0;

	if (c_offset_a != coul_nv.c_offset_a) {
		coul_nv.c_offset_a = c_offset_a;
		smartstar_coul_trace("new c_offset: a %d",
				     (s32)coul_nv.c_offset_a);
	}
	return 0;
}

/* 延时 500 ms，待库仑计校准完成 */
void hi6xxx_late_init(void)
{
	u32 vbatt;
	s32 ibatt;

	vbatt = hi6xxx_get_battery_voltage();
	ibatt = hi6xxx_get_batt_current();
	smartstar_coul_trace("vbatt %d, ibatt %d", vbatt, ibatt);

	get_initial_ocv();
	smartstar_coul_inf("coulometer register success");
}

s32 hi6xxx_init(void)
{
	s32 ret;
	const struct chg_configure *config = chg_configure_get();

	this_coul = &g_hi6xxx_coul;
	ret = chg_coulometer_register(&g_hi6xxx_coul, COUL_TYPE);
	if (ret != 0) {
		smartstar_coul_err("coulometer register fail %d", ret);
		return -1;
	}

	r_pcb = config->coul_r_pcb;
	r_coul_mohm = config->r_coul_mohm;
	c_offset_a = config->current_offset_a;
	if (hi6xxx_get_nv_info() == 0)
		set_coul_nv_read_flag(NV_READ_SUCCESS);
	else
		set_coul_nv_read_flag(NV_READ_FAIL);

	hi6xxx_coul_chip_init();
	hi6xxx_coul_reset(); /* 打开库仑计进行一次校准 */
#ifdef FASTBOOT_PLATFORM_HI6932
	mdelay(500); /* 延时 500 ms，待库仑计校准完成 */

	hi6xxx_late_init();
#endif
	return 0;
}

