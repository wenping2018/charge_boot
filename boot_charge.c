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

#include <libfdt.h>
#include <mbb_chg.h>
#if (MBB_CHG_PLATFORM_BALONG == FEATURE_ON)
#include <bsp_pmu.h>

#include <fdrv_module.h>
#endif
#include "charge.h"
#include "charging_chip.h"
#include "platform_gen.h"
#include "coulometer.h"
#include "wireless_charge.h"
#include "ext_charge.h"
#include "bsp_adc.h"

/* 电池短路电压门限(mV)_ */
#define BAT_CHECK_SHORTED_VOLT 1000
#define BAT_CHECK_VOLT_OVER_MAX 4500
/* 高温关机温度门限 */
#define OVER_TEMP_SHUTDOWN_THRESHOLD_DEFAULT 61
/* 低温关机温度门限 */
#define LOW_TEMP_SHUTDOWN_THRESHOLD_DEFAULT (-20)
#define BOOT_BATT_SHORTED_CHECK_TIME 25
#define BOOT_PLUS_CHARGING_ON_TIME 10
#define TRICKLE_CHARGING_TIMES 10
#define BATT_RECHARGINE_LOW_TEMP 3
#define BATT_RECHARGINE_HIGH_TEMP 52
#define BOOT_TRICKLE_CHARGE_TIME 180
#define BAT_NTC_RESISTANCE_ABNORMAL_TEMP 70
#define LED_BLINK_TIME 500
#define LOW_BATTERY_SHOW_ERR_TIME 3000
#define SHUT_DOWN_SHOW_ERR_TIME 1000
#define OVER_TEMP_SHOW_ERR_TIME 3000
#define DISCHARG_TIME 2000 /* 电池电压采集前停充防止虚高虚低 */
#define VOLTAGE_RECHECK_TIME 1000

/* 电池激活校准次数 */
#define BATT_ACTIVATE_COUNT 3
#define COUL_CALI_COUNT 22
#define DEFAULT_VOLTAGE 4000
/* NV项宏定义 */
/* NV_ID_MSP_BATTERY_TEMP_CFG */
#define  NV_OVER_TEMP_SHUTOFF_PROTECT 50016
/* NV_ID_MBB_BATT_LOW_TEMP_PROTECT */
#define  NV_LOW_TEMP_SHUTOFF_PROTECT 50717
/* NV_TEST_POWERUP_MODE_CONTROL_FLAG */
#define  NV_POWERUP_MODE 50364
/* NV_CHG_SHUTOFF_TEMP_PROTECT_I */
#define  NV_BATT_TEMP_PROTECT_I 50385
/* NV_CHG_SHUTOFF_VOLT_PROTECT_I暂不使用 */
#define  NV_BATT_VOLT_PROTECT_I 50386
#define NV_BATT_VOLT_CALI_I 50344

/* 比较3次 */
#define MAX_CMP_NUM 3
#define chg_cmp_three_times(func, sign, value, result)			\
	do {								\
		s32 __i;						\
		s32 __c;						\
		for (__i = 0, __c = 0; __i < MAX_CMP_NUM; __i++) {	\
			if (func sign value)				\
				__c++;					\
			chg_platform_msleep(1);				\
		}							\
		(result) = (__c++ == MAX_CMP_NUM);			\
	} while (0)

s32 g_chg_log_level = CHG_LOG_MAX;

static s32 calculate_volt(s32 orig_val, struct vbat_calibration_type cali_para,
			  struct batt_volt_theory theory_volt)
{
	s32 xmin;
	s32 ymin;
	s32 xmax;
	s32 ymax;
	s32 vbat_cali;

	/* 计算电池电压校准值 */
	xmin = cali_para.min_value;     /* 电池电压校准阈值，nv配置文件 */
	xmax = cali_para.max_value;
	ymin = theory_volt.theory_min_volt;     /* 电池电压校准阈值，dts配置文件 */
	ymax = theory_volt.theory_max_volt;
	if ((xmax <= xmin) || (ymax <= ymin)) {
		chg_err("volt before %dmV, cali_para err", orig_val);
		return orig_val;
	}
    chg_dbg("xmin:%d, xmax:%d, ymin:%d, ymax:%d", xmin, xmax, ymin, ymax);
    // y = (y2-y1)/(x2-y1)*x + y1 ,一元一次方程 计算电池电压
	vbat_cali = ymin + (orig_val - xmin) * (ymax - ymin) / (xmax - xmin);
	chg_dbg("volt before %dmV,volt after %dmV", orig_val, vbat_cali);
	return vbat_cali;
}

static s32 boot_get_battery_voltage(void)
{
	const struct chg_configure *config = chg_configure_get();
	s32 voltage;
	s32 low_lmt;
	s32 high_lmt;
	struct batt_volt_theory theory_volt;
	struct vbat_calibration_type cali_para = {0};
	s32 err;

	/* 库仑计功能生效时从库仑计获取电池电压 */
	voltage = coul_get_battery_voltage();
	if (voltage != VOLTAGE_INVALID)
		return voltage;

	voltage = chg_platform_get_voltage(PLT_VOLT_CHAN_BATTERY_VOLTAGE);
	/* 根据分压电阻计算电池电压 */
	low_lmt = config->adc_para.batt_volt_division[1];
	high_lmt = config->adc_para.batt_volt_division[0];
	if (high_lmt != 0)
		voltage = voltage * low_lmt / high_lmt;
	else
		chg_err("batt_volt_division high lmt is ZERO");
	err = platform_get_nv_info(NV_BATT_VOLT_CALI_I, (u8 *)&cali_para,
				   sizeof(struct vbat_calibration_type));
	if (err) {
		chg_err("cali_para get fail");
		return voltage;
	}
	theory_volt = config->theory_volt;
	voltage = calculate_volt(voltage, cali_para, theory_volt);
	return voltage;
}

static s32 voltage_to_thermal(s32 volt_value, const struct volt_to_temp *table,
			      u32 table_size)
{
	u32 idx = 0;
	bool desending_flag = true;
	s32 x0;
	s32 y0;
	s32 x1;
	s32 y1;
	s32 y;

	if (!table) {
		chg_err("invalid input para");
		return volt_value;
	}

	/* 判断表是按电压值升序or降序 */
	if (table_size > 1) {
		if (table[0].voltage < table[1].voltage)
			desending_flag = false;
	}

	/* 按照升/降序查表 */
	if (desending_flag == true) {
		while (idx < table_size) {
			if ((s32)table[idx].voltage < volt_value)
				break;
			idx++;
		}
	} else {
		while (idx < table_size) {
			if ((s32)table[idx].voltage > volt_value)
				break;
			idx++;
		}
	}

	/* 极限值判断，其他值公式求解 */
	if (idx == 0)
		return table[0].temperature;
	if (idx == table_size)
		return table[table_size - 1].temperature;

	x0 = table[idx - 1].temperature;
	x1 = table[idx].temperature;
	y0 = table[idx - 1].voltage;
	y1 = table[idx].voltage;
	y = volt_value;
    chg_err("voltage_to_thermal idx:%d x0[%d]:x1[%d]", idx, x0, x1);
	/* 防止斜率计算非法 */
	if (y0 == y1) {
		chg_err("slop invalid");
		return x0;
	}

	return ((x0 - x1) * (y - y0) / (y0 - y1)) + x0;
}

/* 获取温度参数 */
static s32 get_raw_temperature(enum chg_platform_voltage_channel channel)
{
	s32 voltage;
	s32 temperature = 0;
	const struct chg_configure *config = chg_configure_get();

	voltage = chg_platform_get_voltage(channel);
	switch (channel) {
	case PLT_VOLT_CHAN_BATTERY_THERMAL:
		temperature = voltage_to_thermal(voltage, config->batt_temp_vt,
						 config->batt_temp_vt_num);
		break;
	default:
		break;
	}

	chg_dbg("channel %d temperature =%d", channel, temperature);
	return temperature;
}

static void boot_show_over_temp(enum chg_display_type type)
{
	const struct chg_configure *cfg = chg_configure_get();

	if (cfg->led_overtemp_type == OVERTEMP_BATT_LED_BLINK) {
		chg_platform_display(DISPLAY_CHARGING);
		chg_platform_msleep(LED_BLINK_TIME);
	} else {
		chg_platform_display(type);
		chg_platform_msleep(OVER_TEMP_SHOW_ERR_TIME);
	}
}

/*
 * 功能描述 : 检测电池是否过温
 * 注意事项 : 本函数依赖与ADC电池电压检测模块提供的电压读取接口
 * 驱动适配层提供的充电芯片使能接口
 */
static bool battery_over_temp_check(void)
{
	s32 batt_temp;
	bool ret = false;
	static bool over_temp;

	batt_temp = chg_get_batt_temperature();
	chg_trace("batt_temp=%d", batt_temp);
	/* 大于55度小于0度停充 */
	if (over_temp == false) {
		if (((batt_temp > BATT_STOP_CHARGINE_LOW_TEMP) &&
		     (batt_temp < BATT_STOP_CHARGINE_HIGH_TEMP)) ||
		     (batt_temp <= BATT_NOT_PRESENCE_TEMP)) {
			ret = false;
		} else {
			if (batt_temp >= BATT_STOP_CHARGINE_HIGH_TEMP) {
				chip_set_charger_enable(false);
				boot_show_over_temp(DISPLAY_OVER_HEATED);
			} else if (batt_temp <= BATT_STOP_CHARGINE_LOW_TEMP) {
				chip_set_charger_enable(false);
				boot_show_over_temp(DISPLAY_TEMPRATURE_LOW);
			}
			chg_warn("batt over temp");
			ret = true;
		}
	} else {
		/* 大于3度小于52度复充 */
		if (((batt_temp > BATT_RECHARGINE_LOW_TEMP) &&
		     (batt_temp < BATT_RECHARGINE_HIGH_TEMP)) ||
		     (batt_temp <= BATT_NOT_PRESENCE_TEMP)) {
			chg_warn("batt temp resum");
			ret = false;
		} else {
			if (batt_temp >= BATT_RECHARGINE_HIGH_TEMP) {
				chip_set_charger_enable(false);
				boot_show_over_temp(DISPLAY_OVER_HEATED);
			} else if (batt_temp <= BATT_RECHARGINE_LOW_TEMP) {
				chip_set_charger_enable(false);
				boot_show_over_temp(DISPLAY_TEMPRATURE_LOW);
			}
			ret = true;
		}
	}

	over_temp = ret;
	return ret;
}

/* 检测电池是否在位 */
bool chg_batt_present(void)
{
	bool cmp_ret = false;
	bool present = false;

	chg_cmp_three_times(chg_get_batt_temperature(),
			    <=, BATT_NOT_PRESENCE_TEMP, cmp_ret);

	present = !cmp_ret;
    chg_err("chg_batt_present:%d", present);
	if (!present)
		chg_err("battary is not present");
	return present;
}

/* 电池不在位时处理 */
void do_battery_absent(void)
{
	coul_battery_remove_handle();
	while (true) {
		chg_platform_display(DISPLAY_BATTERY_BAD);
		chg_platform_msleep(LED_BLINK_TIME);
		chg_platform_display(DISPLAY_BATTERY_BAD);
		chg_platform_msleep(LED_BLINK_TIME);

		if (chg_batt_present())
			break;

		if (!chip_is_charger_present()) {
			chg_platform_msleep(SHUT_DOWN_SHOW_ERR_TIME);
			chg_platform_shutdown(PLATFORM_SHUTDOWN_BATTERY_LOW);
		}
	}

	chg_platform_shutdown(PLATFORM_SHUTDOWN_BATTERY_LOW);
}

static bool is_over_shorted_voltage(void)
{
	bool cmp_ret = false;

	chg_cmp_three_times(boot_get_battery_voltage(), >=,
			    BAT_CHECK_SHORTED_VOLT, cmp_ret);
	if (cmp_ret == false) {
		chg_warn("finally vbat=%d", boot_get_battery_voltage());
		return false;
	}
	return true;
}

static void boot_show_charging(void)
{
	chg_platform_display(DISPLAY_CHARGING);
	chg_platform_msleep(LED_BLINK_TIME);
	chg_platform_display(DISPLAY_CHARGING);
	chg_platform_msleep(LED_BLINK_TIME);
}

/* 检测电池是否短路 */
static bool is_battery_shorted(void)
{
	s32 i;
	s32 index;

	if (is_over_shorted_voltage())
		return false;

	for (index = 0; index < BOOT_BATT_SHORTED_CHECK_TIME; index++) {
		/* 电池过温停止充电显示 */
		if (battery_over_temp_check() == true) {
			chip_set_charger_enable(false);
			return false;
		}

		chip_set_charger_enable(true);
		/* 充电10s */
		for (i = 0; i < BOOT_PLUS_CHARGING_ON_TIME; i++) {
			boot_show_charging();
			chip_reset_ic_watchdog_timer();
			if (!chg_batt_present() || !chip_is_charger_present())
				return false;
		}

		chip_set_charger_enable(false);
		chip_reset_ic_watchdog_timer();
		chg_platform_msleep(DISCHARG_TIME); /* 脉冲充电，防止虚高虚低 */

		if (!chg_batt_present() || !chip_is_charger_present()) {
			chg_warn("charger output during batt_shorted_check");
			return false;
		}
		coul_reset(); /* 库仑计校准后重新读取电压否则电压读取可能不准 */
		if (is_over_shorted_voltage())
			return false;

		chg_warn("vbat=%d check:%d", boot_get_battery_voltage(), index);
	}

	chg_err("battery shorted");
	return true;
}

static bool is_battery_over_volt_max(void)
{
	bool cmp_ret = false;
	s32 index;

	for (index = 0; index < BOOT_BATT_SHORTED_CHECK_TIME; index++) {
		chg_cmp_three_times(boot_get_battery_voltage(), >,
				    BAT_CHECK_VOLT_OVER_MAX, cmp_ret);
		if (cmp_ret == false) {
			chg_warn("finally vbat=%d", boot_get_battery_voltage());
			return false;
		}
		chg_platform_msleep(VOLTAGE_RECHECK_TIME);
		coul_reset(); /* 电压采集异常，库仑计重新校准 */
	}
	return true;
}

static bool is_battery_volt_abnormal(void)
{
	if (is_battery_shorted() || is_battery_over_volt_max())
		return true;
	return false;
}

static void boot_show_bad_battery(void)
{
	chg_platform_display(DISPLAY_BATTERY_BAD);
	while (true) {
		if (!chip_is_charger_present()) {
			chg_platform_msleep(SHUT_DOWN_SHOW_ERR_TIME);
			chg_platform_shutdown(PLATFORM_SHUTDOWN_BATTERY_LOW);
			return;
		}
		chg_platform_msleep(LED_BLINK_TIME);
		chg_platform_display(DISPLAY_BATTERY_BAD);
	}
}

/* 对单板能否开机工作电池温度区间进行判断,如果过温进行显示 */
static bool can_battery_temp_poweron(void)
{
	bool cmp_ret = false;
	const struct chg_configure *cfg = chg_configure_get();

	/*
	 * 连续判断三次温度值确定是否能开机工作,
	 * 单板不可开机工作电池温度区间判断和kernel阶段保持一致
	 * 当前是≤-20℃或≥61℃
	 */
	chg_cmp_three_times(chg_get_batt_temperature(),
			    >=, OVER_TEMP_SHUTDOWN_THRESHOLD_DEFAULT, cmp_ret);
	if (cmp_ret == true) {
		chg_err("over temp , batt_temp:%d", chg_get_batt_temperature());
		if (cfg->over_temp_show)
			chg_platform_display(DISPLAY_OVER_HEATED);
		else
			chg_platform_display(DISPLAY_BATTERY_BAD);
		chg_platform_msleep(LED_BLINK_TIME);
		return false;
	}

	chg_cmp_three_times(chg_get_batt_temperature(),
			    <=, LOW_TEMP_SHUTDOWN_THRESHOLD_DEFAULT, cmp_ret);
	if (cmp_ret == true) {
		chg_err("over temp , batt_temp:%d", chg_get_batt_temperature());
		if (cfg->over_temp_show)
			chg_platform_display(DISPLAY_TEMPRATURE_LOW);
		else
			chg_platform_display(DISPLAY_BATTERY_BAD);
		chg_platform_msleep(LED_BLINK_TIME);
		return false;
	}
	return true;
}

static void save_battery_id_to_shmen(void)
{
	s32 voltage;

	voltage = chg_platform_get_voltage(PLT_VOLT_CHAN_BATTERY_ID);
	if (voltage < 0) {
		chg_err("get battery id voltage fail");
		return;
	}
	/* 什么用途 ，没有返回任何东西 */
	chg_trace("battery id voltage=%d", voltage);
}

/* 判断目前是否为非工厂模式下的电池不在位开机使能模式 */
static bool can_no_battery_boot(void)
{
	s32 ret;
	struct powerup_mode powerup_mode_value = {0};

	ret = platform_get_nv_info(NV_POWERUP_MODE,
				   (uint8_t *)&powerup_mode_value,
				   sizeof(struct powerup_mode));
	if (ret != 0) {
		chg_err("read nv fail");
		return false;
	}

	chg_warn("no_battery_powerup_enable =%d",
		 powerup_mode_value.no_battery_powerup_enable);
	return powerup_mode_value.no_battery_powerup_enable;
}

/* 判断目前是否为插入USB强制开机使能模式 */
static bool is_exception_poweroff_poweron_enable(void)
{
	s32 ret;
	struct powerup_mode powerup_mode_value = {0};

	ret = platform_get_nv_info(NV_POWERUP_MODE,
				   (uint8_t *)&powerup_mode_value,
				   sizeof(struct powerup_mode));
	if (ret != 0) {
		chg_err("read nv fail");
		return false;
	}

	chg_warn("exception_poweroff_poweron_enable=%d",
		 powerup_mode_value.exception_poweroff_poweron_enable);
	return powerup_mode_value.exception_poweroff_poweron_enable;
}

bool chg_no_err_handle(void)
{
	bool ftm = false;
	bool no_battery_powerup = false;

	ftm = chg_platform_is_ftm_mode();
	no_battery_powerup = can_no_battery_boot();
	chg_dbg("ftm=%d, no_battery_powerup=%d", ftm, no_battery_powerup);
	return ftm || no_battery_powerup;
}

static void chg_log_level_init(void)
{
	s32 ret;
	struct powerup_mode value = {0};

	ret = platform_get_nv_info(NV_POWERUP_MODE, (u8 *)&value,
				   sizeof(struct powerup_mode));
	if (ret != 0) {
		chg_err("read nv NV_POWERUP_MODE fail");
		return;
	}

	g_chg_log_level = value.log_level;
}

static void boot_show_battery_lower(void)
{
	chg_platform_display(DISPLAY_BATTERY_LOWER);
	chg_platform_msleep(LOW_BATTERY_SHOW_ERR_TIME);
}

static void trickle_charging_exception(void)
{
	if (!chg_batt_present()) {
		do_battery_absent();
		return;
	}
	if (!chip_is_charger_present()) {
		chg_err("charger is absent, shutdown");
		boot_show_battery_lower();
		chg_platform_shutdown(PLATFORM_SHUTDOWN_BATTERY_LOW);
		return;
	}
	if (is_battery_shorted()) {
		boot_show_bad_battery();
		return;
	}
}

static bool should_exit_trickle_charging(s32 batt_voltage)
{
	const struct chg_configure *cfg = chg_configure_get();

	/* 如果涓流充电期间电池电压大于3.0V，则跳出涓流充电进行开机处理 */
	if (batt_voltage > cfg->exit_boot_chg_volt) {
		chg_trace("exit trickle charging,going to power down charging");
		chg_platform_set_powdown_charging(true);
		return true;
	}
	return false;
}

static void battery_temp_exception_proc(void)
{
	while (true) {
		if (can_battery_temp_poweron() == true) {
			chg_platform_display(DISPLAY_OK);
			break;
		}
		if (!chip_is_charger_present()) {
			chg_platform_msleep(OVER_TEMP_SHOW_ERR_TIME);
			chg_platform_shutdown(
				PLATFORM_SHUTDOWN_THERMAL_PROTECT);
			return;
		}
	}
}

static void do_trickle_charging(void)
{
	s32 voltage;
	s32 wait;
	s32 trickle_times = 0;
	const struct chg_configure *cfg = chg_configure_get();

	chg_trace("begin trickle charging");
	trickle_charging_exception();
	voltage = boot_get_battery_voltage();
	chg_trace("while poll vbat=%d ", voltage);

	while (trickle_times < BOOT_TRICKLE_CHARGE_TIME) {
		if (!can_battery_temp_poweron()) {
			chg_platform_msleep(SHUT_DOWN_SHOW_ERR_TIME);
			chg_platform_shutdown(
				PLATFORM_SHUTDOWN_THERMAL_PROTECT);
			return;
		}
		/* 电池温度正常 */
		if (!battery_over_temp_check()) {
			chip_set_charger_enable(true);
			/* 充10S钟 */
			for (wait = 0; wait < TRICKLE_CHARGING_TIMES; wait++) {
				chip_reset_ic_watchdog_timer();
				boot_show_charging();
				trickle_charging_exception();
			}
			trickle_times++;
		}

		voltage = boot_get_battery_voltage();
		chg_info("vbat=%d charging=%d", voltage, chip_is_ic_charging());
		if (should_exit_trickle_charging(voltage)) {
			coul_update_pmu_ocv(cfg->exit_boot_chg_volt);
			return;
		}
	}
	/* 涓充时间大于30分钟，认为电池异常，进行坏电池提示 */
	if (trickle_times >= BOOT_TRICKLE_CHARGE_TIME) {
		chg_err("charg_time over 30min, CHARGE_BATTERY_BAD");
		chip_set_charger_enable(false);
		boot_show_bad_battery();
	}
}

static void do_charger_present(s32 vbatt)
{
	const struct chg_configure *config = chg_configure_get();

	if (vbatt > config->exit_boot_chg_volt) {
		if ((vbatt < config->power_on_volt) &&
		    (!chg_platform_is_powdown_charging())) {
			boot_show_battery_lower();
			chg_platform_display(DISPLAY_OK);
			chg_platform_set_powdown_charging(true);
			chg_trace("powerdown charging, go on booting");
			chg_trace("kernel deal with low power");
			return;
		}
		chg_trace("everything is ok, go on booting");
		return;
	}
	do_trickle_charging();
}

static void do_charger_absent(s32 vbatt)
{
	const struct chg_configure *config = chg_configure_get();

	if (chg_platform_is_powdown_charging())
		chg_platform_shutdown(PLATFORM_SHUTDOWN_ADPATER_REMOVE);

	if (vbatt <= config->power_on_volt) {
		boot_show_battery_lower();
		chg_platform_shutdown(PLATFORM_SHUTDOWN_BATTERY_LOW);
		return;
	}
	chg_trace("everything is ok, go on booting");
}

/* 充电处理 */
void chg_boot_process(void)
{
    s32 vbatt;
    s32 tbatt;

/* 设置插入sw_power_off控制kernel 挂机时是否usb插入开机 */
    set_sw_power_off_by_cmdline();

/* 如果没有mbb_charge.dtsi，则充电流程跳过 */
    if (chg_configure_is_done() != CHG_CFG_INIT_OK) {
        chg_err("chg configure is not done, break!");
        return;
    }

/*
 * 工厂或老化测试模式下直接允许开机处理
 * 可维可测允许电池不在位开机
 */
    if (chg_no_err_handle()) {
        chg_trace("no battery power up, no powerdown charging");
        chg_platform_set_powdown_charging(false);
        set_batt_voltage_by_cmdline();
        return;
    }
    save_battery_id_to_shmen();

    if (is_exception_poweroff_poweron_enable()) {
        chg_trace("no powerdown charging mode");
        chg_platform_set_powdown_charging(false);
        set_batt_voltage_by_cmdline();
        return;
    }

    if (chg_platform_is_powdown_charging()) {
        chg_trace("boot mode is power down charging");
        chg_platform_set_powdown_charging(true);
    }

    if (!chg_batt_present()) {
        do_battery_absent();
        return;
    }

    if (is_battery_volt_abnormal()) {
        boot_show_bad_battery();
        return;
    }
/* 启动阶段要求电池温度异常不进行开机，在boot阶段提示温度异常 */
    battery_temp_exception_proc();
    tbatt = chg_get_batt_temperature();
    vbatt = boot_get_battery_voltage();
    chg_trace("battery vbat=%d, tbatt=%d", vbatt, tbatt);

    if (chip_is_charger_present()) {
        do_charger_present(vbatt);
    } else {
        do_charger_absent(vbatt);
    }
/* 把电池电压传递给cmdline，adc在kernel启动时，被modem控制，modem不能读电压 */
    set_batt_voltage_by_cmdline();
}
#if (MBB_CHG_PLATFORM_QUALCOMM == FEATURE_ON)
void chg_boot_init(void)
#else /* MBB_CHG_PLATFORM_BALONG == FEATURE_ON */
s32 chg_boot_init(void)
#endif
{
	chg_log_level_init();
#if (MBB_CHG_PLATFORM_BALONG == FEATURE_ON)
    chg_configure_init();
    /* 如果没有mbb_charge.dtsi，则充电流程跳过 */
    if (chg_configure_is_done() != CHG_CFG_INIT_OK) {
        chg_err("chg configure is not done, break!");
        return 0;
    }
#endif
	chg_chip_do_initcall();
    chg_chip_probe();
	chg_coul_initcall();
	if (chg_support_extchg() != 0) {
		chg_extchg_init();
		chg_wireless_init();
	}
#if (MBB_CHG_PLATFORM_BALONG == FEATURE_ON)
	return 0;
#endif
}

s32 chg_get_batt_temperature(void)
{
    s32 ret = chip_get_raw_temperature();
    if (ret != ZEROK) { /* 如果芯片端测得温度是绝对零度，这走平台断读取温度 */
        return ret;
    }
	return get_raw_temperature(PLT_VOLT_CHAN_BATTERY_THERMAL);
}

s32 chg_boot_get_batt_volt_value(void)
{
	return boot_get_battery_voltage();
}

bool chg_boot_is_powdown_charging(void)
{
	return chg_platform_is_powdown_charging();
}

#ifndef FASTBOOT_PLATFORM_HI6932
#if (MBB_CHG_PLATFORM_QUALCOMM == FEATURE_ON)
void chg_boot_late_init(void)
#else /* MBB_CHG_PLATFORM_BALONG == FEATURE_ON */
s32 chg_boot_late_init(void)
#endif
{
	if (chg_support_extchg() != 0)
		chg_wireless_late_init();
	chg_coul_late_initcall();
#if (MBB_CHG_PLATFORM_BALONG == FEATURE_ON)
	return 0;
#endif
}

#if (MBB_CHG_PLATFORM_BALONG == FEATURE_ON)
module_init("boot_charger", hiboot_mod_level_charger, chg_boot_init, 0);
#endif
#endif
