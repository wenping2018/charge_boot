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

#include "ext_charge.h"

#define RT7885_SLAVE_I2C_ADDR 0x1B
#define RT7885_FW_VER_REG 0x01
#define RT7885_PORT_A_CTRL_REG 0x10
#define RT7885_PORT_STATUS_REG 0x0A
#define RT7885_IRQ_REG 0x0B

#define RT7885_PORT_A_ATTACH_MASK 0x0001
#define RT7885_PORT_A_ATTACH 0x0001
#define RT7885_TYPE_C_ATTACH_MASK BIT(8)
#define RT7885_TYPE_C_ATTACH 0x0100
#define RT7885_CTRL_C_INPUT_9V_SEL BIT(0)
#define RT7885_CTRL_TYPE_C_OUT_EN BIT(8)
#define RT7885_CTRL_TYPE_A_OUT_EN BIT(9)
#define RT7885_CTRL_TYPE_A_DETACH_EN BIT(10)
#define RT7885_CTRL_WIRELESS_EN BIT(12)
#define RT7885_WIRELESS_POWER_PROFILE_SHIFT 12U
#define WIRELESS_POWER_5V (0X00 << RT7885_WIRELESS_POWER_PROFILE_SHIFT)

#define RT7885_POWER_PROFILE_CTRL 0x11
#define POWER_PROFILE_SHIFT 0U

#define POWER_5V_MIN (0X01 << POWER_PROFILE_SHIFT)
#define POWER_5V_DEFAULT (0X03 << POWER_PROFILE_SHIFT)

#define RT7885_INVAILD_VER (-1)

static struct ext_chip *g_this_ext_chip;

static s32 rt7885_i2c_read(u8 reg, u16 *val)
{
	s32 ret;

	ret = bsp_i2c_word_data_receive(g_this_ext_chip->address, reg, val);
	if (ret < 0) {
		chg_err("I2CR[0x%x] fail", reg);
		return ret;
	}
	return 0;
}

static s32 rt7885_i2c_write(u8 reg, u16 val)
{
	s32 ret;

	ret = bsp_i2c_word_data_send(g_this_ext_chip->address, reg, val);
	if (ret < 0) {
		chg_err("I2CW[0x%x] = 0x%x fail", reg, val);
		return ret;
	}
	return 0;
}

static s32 rt7885_i2c_update_bits(u8 reg, u16 data, u16 mask)
{
	s32 ret;
	u16 reg_data;
	u16 reg_value;

	ret = rt7885_i2c_read(reg, &reg_value);
	if (ret < 0)
		return ret;

	/* get two bytes */
	reg_data = reg_value & 0xFFFF;
	reg_data &= ~mask;
	reg_data |= (data & mask);
	return rt7885_i2c_write(reg, reg_data);
}

static void rt7885_gpio_wakeup_set(u32 gpio)
{
	s32 ret;

	ret = chg_set_gpio_value(gpio, GPIO_ENABLE);
	if (ret != 0) {
		chg_err("set_gpio fail %d", ret);
		return;
	}

	chg_platform_msleep(50); /* delay 50 ms, wake up 7885 */
	ret = chg_set_gpio_value(gpio, GPIO_DISABLE);
	if (ret != 0) {
		chg_err("set_gpio fail %d", ret);
		return;
	}
}

static void rt7885_gpio_wakeup_default_set(u32 gpio)
{
	s32 ret;

	ret = chg_set_gpio_value(gpio, GPIO_DISABLE);
	if (ret != 0) {
		chg_err("set_gpio fail %d", ret);
		return;
	}

	chg_platform_msleep(50); /* delay 50 ms, wake up 7885 */
	ret = chg_set_gpio_value(gpio, GPIO_ENABLE);
	if (ret != 0) {
		chg_err("set_gpio fail %d", ret);
		return;
	}
}

static void rt7885_weakeup(void)
{
	u32 gpio;
	u32 wakeup;
	const struct chg_configure *config = chg_configure_get();

	gpio = config->rt7885_reset_gpio;
	wakeup = config->gpio_wakeup_mode;
	if (!wakeup)
		rt7885_gpio_wakeup_default_set(gpio);
	else
		rt7885_gpio_wakeup_set(gpio);
}

static s32 rt7885_set_bit(u8 reg, u16 mask)
{
	chg_dbg("reg 0x%x, mask 0x%x", reg, mask);
	return rt7885_i2c_update_bits(reg, mask, mask);
}

static s32 rt7885_clr_bit(u8 reg, u16 mask)
{
	chg_dbg("reg 0x%x, mask 0x%x", reg, mask);
	return rt7885_i2c_update_bits(reg, 0, mask);
}

static s16 rt7885_get_fw_version(void)
{
	s32 ret;
	u16 val;

	ret = rt7885_i2c_read(RT7885_FW_VER_REG, &val);
	if (ret < 0) {
		chg_err("get_fw_version fail");
		return RT7885_INVAILD_VER;
	}
	chg_info("rt7885 fw version = %d", (s16)val);
	return (s16)val;
}

static s32 rt7885_set_usb_c_out_en(bool enable)
{
	bool ret = false;

	chg_info("enable %d", enable);
	if (enable == true)
		ret = rt7885_set_bit(RT7885_PORT_A_CTRL_REG,
				     RT7885_CTRL_TYPE_C_OUT_EN);
	else
		ret = rt7885_clr_bit(RT7885_PORT_A_CTRL_REG,
				     RT7885_CTRL_TYPE_C_OUT_EN);
	if (ret == false)
		return -1;
	return 0;
}

static s32 rt7885_set_usb_a_out_en(bool enable)
{
	bool ret = false;

	chg_info("enable %d", enable);
	if (enable == true)
		ret = rt7885_set_bit(RT7885_PORT_A_CTRL_REG,
				     RT7885_CTRL_TYPE_A_OUT_EN);
	else
		ret = rt7885_clr_bit(RT7885_PORT_A_CTRL_REG,
				     RT7885_CTRL_TYPE_A_OUT_EN);
	if (ret == false)
		return -1;
	return 0;
}

static bool rt7885_is_port_a_attach(void)
{
	s32 ret;
	u16 val;

	ret = rt7885_i2c_read(RT7885_PORT_STATUS_REG, &val);
	if (ret != 0) {
		chg_err("get port status fail");
		return false;
	}

	val &= RT7885_PORT_A_ATTACH_MASK;
	if (val == RT7885_PORT_A_ATTACH) {
		chg_info("port a is attach");
		return true;
	}
	chg_info("port a is not attach");
	return false;
}

static bool rt7885_is_port_c_attach(void)
{
	s32 ret;
	u16 val;

	ret = rt7885_i2c_read(RT7885_PORT_STATUS_REG, &val);
	if (ret != 0) {
		chg_err("get port c status fail");
		return false;
	}

	val &= RT7885_TYPE_C_ATTACH_MASK;
	if (val == RT7885_TYPE_C_ATTACH) {
		chg_info("port c is attach");
		return true;
	}
	chg_info("port c is not attach");
	return false;
}

static bool rt7885_clr_irq(void)
{
	s32 ret;
	u16 val;

	ret = rt7885_i2c_read(RT7885_IRQ_REG, &val);
	if (ret != 0) {
		chg_err("read RT7885_IRQ_REG fail");
		return false;
	}
	chg_err("clr RT7885_IRQ_REG");
	return true;
}

static bool rt7885_open_default_chg(void)
{
	return true;
}

static bool rt7885_open_min_chg(void)
{
	s32 ret;
	const u16 val = POWER_5V_MIN;

	rt7885_set_usb_c_out_en(true);
	rt7885_set_usb_a_out_en(true);
	ret = rt7885_i2c_write(RT7885_POWER_PROFILE_CTRL, val);
	if (ret < 0) {
		chg_err("min power profile fail");
		return false;
	}
	chg_trace("success");
	return true;
}

static s32 rt7885_set_wireless_out_en(bool enable)
{
	s32 ret;
	u16 val0 = POWER_5V_MIN;
	u16 val1 = POWER_5V_MIN;

	rt7885_weakeup();
	if (enable == true)
		ret = rt7885_set_bit(RT7885_PORT_A_CTRL_REG,
				     RT7885_CTRL_WIRELESS_EN);
	else
		ret = rt7885_clr_bit(RT7885_PORT_A_CTRL_REG,
				     RT7885_CTRL_WIRELESS_EN);
	if (ret < 0)
		return -1;
	chg_trace("enable %d", enable);
	rt7885_i2c_read(RT7885_PORT_A_CTRL_REG, &val0);
	rt7885_i2c_read(RT7885_POWER_PROFILE_CTRL, &val1);
	chg_trace("val0 0x%x val1 0x%x", val0, val1);
	return 0;
}

static s32 rt7885_probe(struct ext_chip *chip)
{
	s16 fw_version;

	chg_dbg("chip %s probe", chip->name);
	rt7885_weakeup();
	fw_version = rt7885_get_fw_version();
	if (fw_version == RT7885_INVAILD_VER)
		return -1;
	return 0;
}

static struct ext_operations g_rt7885_chip_operations = {
	.open_default_chg = rt7885_open_default_chg,
	.open_min_chg = rt7885_open_min_chg,
	.set_wireless_out_en = rt7885_set_wireless_out_en,
	.set_usb_c_out_en = rt7885_set_usb_c_out_en,
	.set_usb_a_out_en = rt7885_set_usb_a_out_en,
	.is_port_a_attach = rt7885_is_port_a_attach,
	.is_port_c_attach = rt7885_is_port_c_attach,
	.clr_irq = rt7885_clr_irq,
};

static struct ext_chip g_rt7885_chip = {
	.name = "rt7885",
	.address = RT7885_SLAVE_I2C_ADDR,
	.probe = rt7885_probe,
	.operations = &g_rt7885_chip_operations,
};

s32 rt7885_init(void)
{
	s32 ret;

	g_this_ext_chip = &g_rt7885_chip;
	ret = ext_chip_register(&g_rt7885_chip);
	if (ret != 0) {
		chg_err("rt7885 chip register fail");
		return -1;
	}

	chg_trace("rt7885 chip register success");
	return 0;
}
