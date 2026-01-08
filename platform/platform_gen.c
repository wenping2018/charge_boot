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

#include <mbb_chg.h>
#include "platform_gen.h"
#if (MBB_CHG_PLATFORM_BALONG == FEATURE_ON)
#include <fdrv_gpio.h>
#include <fdrv_timer.h>
#include <bsp_pmu.h>
#include "charge.h"
#include "ext_charge.h"
#endif

#define LED_ON 1
#define LED_OFF 0
#define LED_LTE_RED "lte_led:red"
#define LED_LTE_GREEN "lte_led:green"
#define LED_BREATH "breath_led"
#define LED_BATT_RED "bat_led:red"
#define LED_BATT_GREEN "bat_led:green"
#define LED_MSG_GREEN "msg_led:green"
#define GPIO_LABEL_LEN 10

static enum chg_display_type g_display_type_last = DISPLAY_INVALID;

void chg_platform_msleep(u32 msecs)
{
	mdelay(msecs);
}

bool chg_platform_is_ftm_mode(void)
{
#ifdef MBB_FACTORY
	return true;
#else
	return false;
#endif
}

s32 platform_power_down_charging(void)
{
	if (g_boot_platform_cb.bsp_is_power_down_charging == NULL) {
		chg_err("bsp_is_power_down_charging NULL");
		return false;
	}
    chg_err("bsp_is_power_down_charging:%d", g_boot_platform_cb.bsp_is_power_down_charging());
	return g_boot_platform_cb.bsp_is_power_down_charging();
}

static void platform_set_led_status(const char *led_name, s32 on)
{
	if (g_boot_platform_cb.bsp_set_led_status == NULL) {
		chg_err("bsp_set_led_status NULL");
		return;
	}
	g_boot_platform_cb.bsp_set_led_status(led_name, on);
}

static void platform_oled_display(enum chg_display_type type)
{
	if (g_boot_platform_cb.bsp_oled_display == NULL) {
		chg_err("bsp_oled_display NULL");
		return;
	}
	g_boot_platform_cb.bsp_oled_display(type);
}

static s32 platform_get_adc(u32 channel)
{
	if (g_boot_platform_cb.bsp_get_adc == NULL) {
		chg_err("bsp_get_adc NULL");
		return ADC_VALUE_INVALID;
	}
	return g_boot_platform_cb.bsp_get_adc(channel);
}

s32 platform_i2c_write(u8 dev, u8 reg, u8 data)
{
	if (g_boot_platform_cb.bsp_i2c_byte_data_send == NULL) {
		chg_err("bsp_i2c_byte_data_send NULL");
		return I2C_VALUE_INVALID;
	}
	return g_boot_platform_cb.bsp_i2c_byte_data_send(dev, reg, data);
}

s32 platform_i2c_read(u8 dev, u8 reg, u8 *data)
{
	if (g_boot_platform_cb.bsp_i2c_byte_data_receive == NULL) {
		chg_err("bsp_i2c_byte_data_receive NULL");
		return I2C_VALUE_INVALID;
	}
	return g_boot_platform_cb.bsp_i2c_byte_data_receive(dev, reg, data);
}

static s32 platform_get_i2c_master(const char *name)
{
	if (g_boot_platform_cb.bsp_get_i2c_master == NULL) {
		chg_err("bsp_get_i2c_master NULL");
		return I2C_MASTER_INVALID;
	}
	return g_boot_platform_cb.bsp_get_i2c_master(name);
}

void *platform_mem_alloc(u32 size)
{
	if ((g_boot_platform_cb.bsp_mem_alloc) == NULL) {
		chg_err("bsp_mem_alloc NULL");
		return NULL;
	}
	return g_boot_platform_cb.bsp_mem_alloc(size);
}

bool platform_is_upload_mode(void)
{
	if (g_boot_platform_cb.bsp_is_upload_mode == NULL) {
		chg_err("bsp_is_upload_mode NULL");
		return false;
	}
	return g_boot_platform_cb.bsp_is_upload_mode();
}

struct device_node *platform_find_compatible_node(struct device_node *from,
						  const char *type,
						  const char *compat)
{
	if (g_boot_platform_cb.bsp_find_compatible_node == NULL) {
		chg_err("bsp_find_compatible_node NULL");
		return NULL;
	}
	return g_boot_platform_cb.bsp_find_compatible_node(from, type, compat);
}

s32 platform_get_nv_info(u16 nv, void *data, u32 len)
{
	if (g_boot_platform_cb.bsp_get_nv_info == NULL) {
		chg_err("bsp_get_nv_info NULL");
		return ADC_VALUE_INVALID;
	}
	return g_boot_platform_cb.bsp_get_nv_info(nv, data, len);
}

s32 platform_parse_i2c_master(const void *fdt, s32 chip_node)
{
	s32 i2c_node;
	s32 ret = -1;
	const char *i2c_master_name = NULL;

	i2c_node = fdt_parent_offset(fdt, chip_node);
	if (i2c_node < 0) {
		chg_err("find i2c fdt fail");
		return -1;
	}

	i2c_master_name = fdt_get_name(fdt, i2c_node, &ret);
	if ((ret < 0) || !i2c_master_name) {
		chg_err("get i2c name fail");
		return -1;
	}
	chg_info("i2c_master_name=%s", i2c_master_name);
	return platform_get_i2c_master(i2c_master_name);
}

static void platform_gpio_output(u32 gpio, u32 value)
{
	if (g_boot_platform_cb.bsp_gpio_output == NULL) {
		chg_err("bsp_gpio_output NULL");
		return;
	}
	g_boot_platform_cb.bsp_gpio_output(gpio, value);
}

bool chg_chip_set_cd(bool enable)
{
	const struct chg_configure *config = chg_configure_get();

	if (config->chip_en_gpio < 0)
		return false;
	platform_gpio_output(config->chip_en_gpio, enable);
	return true;
}

const char *get_shutdown_string(enum chg_platform_shutdown_reason reason)
{
	switch (reason) {
	case PLATFORM_SHUTDOWN_BATTERY_ERROR:
		return "PLATFORM_SHUTDOWN_BATTERY_ERROR";
	case PLATFORM_SHUTDOWN_BATTERY_LOW:
		return "PLATFORM_SHUTDOWN_BATTERY_LOW";
	case PLATFORM_SHUTDOWN_THERMAL_PROTECT:
		return "PLATFORM_SHUTDOWN_THERMAL_PROTECT";
	case PLATFORM_SHUTDOWN_ADPATER_REMOVE:
		return "PLATFORM_SHUTDOWN_ADPATER_REMOVE";
	default:
		return "PLATFORM_SHUTDOWN_UNKNOWN";
	}
}

void chg_platform_shutdown(enum chg_platform_shutdown_reason reason)
{
	if (g_boot_platform_cb.bsp_shutdown == NULL) {
		chg_err("bsp_shutdown NULL");
		return;
	}
	g_boot_platform_cb.bsp_shutdown(reason);
}

bool chg_platform_is_powdown_charging(void)
{
	if (chg_platform_is_ftm_mode())
		return false;

	return platform_power_down_charging();
}
#include <securec.h>
#define MAX_CMD_LEN 50
#define NUM_SIZE 11

static char* uint2str(u32 values, char* crtn, u32 size)
{
    const char digits[NUM_SIZE] = "0123456789";
    crtn += size;
    *(--crtn) = '\0';
    do {
        *(--crtn) = digits[values % 10];
    } while (values /= 10);
    return crtn;
}

void set_cust_cmd_by_cmdline(const char* cmd_buffer_prefix, u32 values)
{
    u32 ret = 0;
    char *crtn;
    char cmd_buffer[MAX_CMD_LEN] = {0};
    char config_buffer[MAX_CMD_LEN] = {0};
    crtn = uint2str(values, config_buffer, MAX_CMD_LEN);
    ret |= (u32)strcat_s(cmd_buffer, MAX_CMD_LEN, cmd_buffer_prefix);
    ret |= (u32)strcat_s(cmd_buffer, MAX_CMD_LEN, crtn);
    if (ret) {
        return;
    }
    chg_err("%s", cmd_buffer);
    bsp_sysboot_cmdline_add(cmd_buffer);
}

void set_batt_voltage_by_cmdline(void)
{
    s32 voltage = chg_boot_get_batt_volt_value();
    set_cust_cmd_by_cmdline("batt_voltage=", (u32)voltage);
}

void set_sw_power_off_by_cmdline(void)
{
    const struct chg_configure *config = chg_configure_get();
    set_cust_cmd_by_cmdline("sw_power_off=", config->sw_power_off);
}

void chg_platform_set_powdown_charging(bool pw_flag)
{
	if (g_boot_platform_cb.bsp_set_powdown_charging == NULL) {
		chg_err("bsp_set_powdown_charging NULL");
		return;
	}
	g_boot_platform_cb.bsp_set_powdown_charging(pw_flag);
}

static const char *channel_string(enum chg_platform_voltage_channel channel)
{
	switch (channel) {
	case PLT_VOLT_CHAN_VBUS:
		return "CHANNEL_VBUS";
	case PLT_VOLT_CHAN_BATTERY_ID:
		return "CHANNEL_BATTERY_ID";
	case PLT_VOLT_CHAN_BATTERY_VOLTAGE:
		return "CHANNEL_BATTERY_VOLTAGE";
	case PLT_VOLT_CHAN_BATTERY_THERMAL:
		return "CHANNEL_BATTERY_THERMAL";
	case PLT_VOLT_CHAN_SURFACE:
		return "CHANNEL_SURFACE";
	case PLT_VOLT_CHAN_USBPORT:
		return "CHANNEL_USBPORT";
	default:
		return "UNKNOWN";
	}
}

static s32 find_physical_channel(enum chg_platform_voltage_channel channel)
{
	/*
 	 * chg_configure_get本模块接口，返回静态全局变量地址,该变量在静态编译时
 	 * 已初始化，无需判空.adc_para为结构体变量名，取其地址无需判空
 	 */
	const struct chg_configure *config = chg_configure_get();
	s32 physical_chan;
	const struct adc_parameter *adc_param = &config->adc_para;

	switch (channel) {
	case PLT_VOLT_CHAN_VBUS:
		physical_chan = adc_param->vbus_volt_chan;
		break;
	case PLT_VOLT_CHAN_BATTERY_ID:
		physical_chan = adc_param->batt_id_chan;
		break;
	case PLT_VOLT_CHAN_BATTERY_VOLTAGE:
		physical_chan = adc_param->batt_volt_chan;
		break;
	case PLT_VOLT_CHAN_BATTERY_THERMAL:
		physical_chan = adc_param->batt_temp_chan;
		break;
	case PLT_VOLT_CHAN_SURFACE:
		physical_chan = adc_param->surface_temp_chan;
		break;
	case PLT_VOLT_CHAN_USBPORT:
		physical_chan = adc_param->usb_temp_chan;
		break;
	default:
		physical_chan = -1;
		break;
	}
	return physical_chan;
}

s32 chg_platform_get_voltage(enum chg_platform_voltage_channel channel)
{
	s32 physical_chan;
	s32 volt;

	physical_chan = find_physical_channel(channel);
	if (physical_chan < 0)
		return VOLTAGE_INVALID;

	volt = platform_get_adc(physical_chan);
	if (volt < 0) {
		chg_err("platform get adc value fail");
		return VOLTAGE_INVALID;
	}
	chg_dbg("channel:%s,physical_chan:%d,volt:%d", channel_string(channel),
		physical_chan, (s32)volt);
	return (s32)volt;
}

static void chg_lcd_display(enum chg_display_type type)
{
	if (g_boot_platform_cb.bsp_lcd_show_string == NULL) {
		chg_err("bsp_lcd_show_string NULL");
		return;
	}
	g_boot_platform_cb.bsp_lcd_show_string(type);
}

static void led_lte_display(const char *led_name, s32 onoff)
{
	const struct chg_configure *config = chg_configure_get();

	if (config->led_lte_support == FEATURE_ENABLE)
		platform_set_led_status(led_name, onoff);
}

static void led_battery_display(const char *led_name, s32 onoff)
{
	const struct chg_configure *config = chg_configure_get();

	if (config->led_batt_support == FEATURE_ENABLE)
		platform_set_led_status(led_name, onoff);
}

static void led_breath_display(const char *led_name, s32 onoff)
{
	const struct chg_configure *config = chg_configure_get();

	if (config->led_breath_support == FEATURE_ENABLE)
		platform_set_led_status(led_name, onoff);
}

static void led_msg_display(const char *led_name, s32 onoff)
{
	const struct chg_configure *config = chg_configure_get();

	if (config->led_msg_support == FEATURE_ENABLE)
		platform_set_led_status(led_name, onoff);
}

static void led_battery_blink(void)
{
	static bool blink_flag = true;

	led_lte_display(LED_LTE_RED, LED_OFF);
	led_lte_display(LED_LTE_GREEN, LED_OFF);
	led_breath_display(LED_BREATH, LED_OFF);
	led_battery_display(LED_BATT_RED, LED_OFF);
	led_msg_display(LED_MSG_GREEN, LED_OFF);

	if (blink_flag == true) {
		blink_flag = false;
		led_battery_display(LED_BATT_GREEN, LED_OFF);
	} else {
		blink_flag = true;
		led_battery_display(LED_BATT_GREEN, LED_ON);
	}
}

static void led_battery_lower(void)
{
	led_lte_display(LED_LTE_RED, LED_OFF);
	led_lte_display(LED_LTE_GREEN, LED_OFF);
	led_breath_display(LED_BREATH, LED_OFF);
	led_msg_display(LED_MSG_GREEN, LED_OFF);
	led_battery_display(LED_BATT_RED, LED_ON);
	led_battery_display(LED_BATT_GREEN, LED_OFF);
}

static void led_battery_ok(void)
{
	led_lte_display(LED_LTE_RED, LED_OFF);
	led_battery_display(LED_BATT_RED, LED_OFF);
	led_breath_display(LED_BREATH, LED_ON);
	led_battery_display(LED_BATT_GREEN, LED_ON);
	led_lte_display(LED_LTE_GREEN, LED_ON);
	led_msg_display(LED_MSG_GREEN, LED_ON);
}

static void led_all_green_blink(void)
{
	static bool blink_flag = true;

	led_lte_display(LED_LTE_RED, LED_OFF);
	led_battery_display(LED_BATT_RED, LED_OFF);
	led_msg_display(LED_MSG_GREEN, LED_OFF);

	if (blink_flag == true) {
		blink_flag = false;
		led_lte_display(LED_LTE_GREEN, LED_OFF);
		led_breath_display(LED_BREATH, LED_OFF);
		led_battery_display(LED_BATT_GREEN, LED_OFF);
		led_msg_display(LED_MSG_GREEN, LED_OFF);
	} else {
		blink_flag = true;
		led_lte_display(LED_LTE_GREEN, LED_ON);
		led_breath_display(LED_BREATH, LED_ON);
		led_battery_display(LED_BATT_GREEN, LED_ON);
		led_msg_display(LED_MSG_GREEN, LED_ON);
	}
}

static void led_all_red_blink(void)
{
	static bool blink_flag = true;

	led_lte_display(LED_LTE_GREEN, LED_OFF);
	led_battery_display(LED_BATT_GREEN, LED_OFF);
	led_msg_display(LED_MSG_GREEN, LED_OFF);

	if (blink_flag == true) {
		blink_flag = false;
		led_lte_display(LED_LTE_RED, LED_OFF);
		led_breath_display(LED_BREATH, LED_OFF);
		led_battery_display(LED_BATT_RED, LED_OFF);
	} else {
		blink_flag = true;
		led_lte_display(LED_LTE_RED, LED_ON);
		led_breath_display(LED_BREATH, LED_ON);
		led_battery_display(LED_BATT_RED, LED_ON);
	}
}

static void led_all_blink(void)
{
	const struct chg_configure *config = chg_configure_get();

	if (config->over_temp_shutdown_show == LED_RED_SHOW) {
		led_all_red_blink();
	} else {
		led_all_green_blink();
	}
}

static void led_battery_err(void)
{
	const struct chg_configure *config = chg_configure_get();
	u32 err_blink_type = config->led_batt_err_type;

	if (err_blink_type == FEATURE_ENABLE)
		led_all_green_blink();
	else
		led_all_red_blink();
}

static void chg_led_display(enum chg_display_type type)
{
	switch (type) {
	case DISPLAY_OK:
		led_battery_ok();
		break;
	case DISPLAY_BATTERY_LOWER:
		led_battery_lower();
		break;
	case DISPLAY_CHARGING:
		led_battery_blink();
		break;
	case DISPLAY_BATTERY_BAD:
		led_battery_err();
		break;
	case DISPLAY_OVER_HEATED:
	case DISPLAY_TEMPRATURE_LOW:
		led_all_blink();
		break;
	default:
		chg_err("type[%d] invalid!", type);
		break;
	}
}

static void chg_oled_display(enum chg_display_type type)
{
	platform_oled_display(type);
}

static const char *display_type_string(enum chg_display_type type)
{
	switch (type) {
	case DISPLAY_OK:
		return "DISPLAY_OK";
	case DISPLAY_FAIL:
		return "DISPLAY_FAIL";
	case DISPLAY_BATTERY_LOWER:
		return "DISPLAY_BATTERY_LOWER";
	case DISPLAY_BATTERY_BAD:
		return "DISPLAY_BATTERY_BAD";
	case DISPLAY_OVER_HEATED:
		return "DISPLAY_OVER_HEATED";
	case DISPLAY_TEMPRATURE_LOW:
		return "DISPLAY_TEMPRATURE_LOW";
	case DISPLAY_CHARGING:
		return "DISPLAY_CHARGING";
	default:
		return "DISPLAY_UNKNOWN";
	}
}

void chg_platform_display(enum chg_display_type type)
{
	s32 device;
	const struct chg_configure *config = chg_configure_get();

	chg_warn("%s", display_type_string(type));
	if (type >= DISPLAY_MAX)
		return;
	if (type == g_display_type_last)
		return;

	device = config->display_dev;
	switch (device) {
	case DISPLAY_DEVICE_LED:
		chg_led_display(type);
		break;
	case DISPLAY_DEVICE_LCD:
		chg_lcd_display(type);
		g_display_type_last = type;
		break;
	case DISPLAY_DEVICE_OLED:
		chg_oled_display(type);
		g_display_type_last = type;
		break;
	default:
		chg_err("type[%d] invalid", type);
		break;
	}
}

s32 chg_set_gpio_value(u32 gpio, s32 value)
{
	gpio_set_value(gpio, value);
	chg_dbg("set gpio = %d, enable = %d success", (s32)gpio, value);
	return 0;
}

s32 chg_get_gpio_value(u32 gpio)
{
	s32 ret;

	ret = gpio_get_value(gpio);
	chg_dbg("gpio = %u, ret = %d", (s32)gpio, ret);

	return ret;
}

s32 platform_pmu_reg_write(u32 addr, u32 value)
{
	if (g_boot_platform_cb.bsp_pmu_reg_write == NULL) {
		chg_err("bsp_pmu_reg_write NULL");
		return false;
	}
	return g_boot_platform_cb.bsp_pmu_reg_write(addr, value);
}

s32 platform_pmu_reg_read(u32 addr, u32 *value)
{
	if (g_boot_platform_cb.bsp_pmu_reg_read == NULL) {
		chg_err("bsp_pmu_reg_read NULL");
		return false;
	}
	return g_boot_platform_cb.bsp_pmu_reg_read(addr, value);
}
