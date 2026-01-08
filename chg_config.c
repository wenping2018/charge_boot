/*
 * Copyright (c) Custom Copyright 2019-2020. All rights reserved.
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

#include "charge.h"
#include <mbb_chg.h>
#include <fdrv_memory_layout.h>
#include "platform_gen.h"
#include <device_tree.h>
#include <fdrv_types.h>


#define VT_TABLE_GROUP_DATA_NUM 2

#define TEMPREATURE_OFFSET	2
/* DTS中为防止参数打印过多，仅打印部分参数 */
#define DTS_MAX_PRINT_NUM 6
/* V-T表中,为了防止负数, 温度加了100 */
#define DTS_TEMP_OFFSET 100
#define DTS_CV_VOLT_OFFSET 3
#define COUL_TYPE_INVALID 0xFFFF

const void *g_ddr_acore_dts_addr = NULL;
static struct chg_configure g_boot_config = {
	.chip_en_gpio = NULL_CHIP_EN_GPIO,
	.display_dev = DISPLAY_DEVICE_LCD,
	.chg_configure_done = CHG_CFG_INIT_FAIL,
	.led_overtemp_type = OVERTEMP_LED_TYPE_INVALID,
	.over_temp_shutdown_show = 1,
	.led_batt_err_type = 0,
	.led_lte_support = 0,
	.led_batt_support = 0,
	.led_breath_support = 0,
	.led_msg_support = 0,
	.cv_volt = 4250, /* 默认充电截止电压 */
	.dpm_volt = 4600, /* 默认低压检测电压 */
	.trickle_current = 256, /* 默认涓充电流 */
	.sw_power_off = 0, /* 默认禁用接入usb开机 */
	.trickle_exit_volt = 3000, /* 默认退出涓充电压 */
	.exit_boot_chg_volt = 3000, /* 默认退出涓充电压 */
	.power_on_volt = 3450, /* 默认开机电压 */
	.adc_para = {
		.batt_id_chan = 4,  /* 默认检测通道 这个id目前不使用 */
		.batt_volt_chan = 5,  /* 默认检测通道 */
		.vbus_volt_chan = 2,  /* 默认检测通道 */
		.batt_temp_chan = 4,  /* 默认检测通道 */
		.usb_temp_chan = 4,   /* 默认检测通道 */
		.batt_volt_division = { 470, 1470 },  /* 默认分压电阻分布 */
		.vbus_division = { 200, 804 },  /* 默认分压电阻分布 hiboot 目前未用 */
		.surface_temp_chan = 0,  /* 默认检测通道 */
	},
	.theory_volt = { 3450, 4350 }, /* 默认电压校准参数 */
	.coul_r_pcb = 10000, /* 单位为uΩ，默认10mΩ 目前不使用库仑计 */
	.coul_type = COUL_TYPE_INVALID, /* type无效值 目前不使用库仑计 */
	.r_coul_mohm = 10, /* 目前不使用库仑计 */
	.current_offset_a = 1000000, /* 默认电流补偿值 目前不使用库仑计 */
	/* V-T表 */
	.batt_temp_vt_num = 0,
	.batt_temp_vt = NULL,
};

static void boot_parse_vt_table(struct device_node *np, const char *name,
				struct volt_to_temp **p_vt, u32 *p_num)
{
	u32 i;
	u32 vt_num = 0;
	s32 *vt_table = NULL;

	of_property_read_u32_array(np, "batt_temp_vt_num", &vt_num, 1);
	if (!vt_num) {
		chg_err("node=%s read batt_temp_vt_num fail", name);
		return;
	}
	vt_table = (s32 *)platform_mem_alloc(vt_num);
	if (!vt_table) {
		chg_err("node=%s V-T table alloc fail", name);
		return;
	}
	of_property_read_u32_array(np, "batt_temp_vt", (u32 *)vt_table, vt_num);
	chg_dbg("node=%s num=%d", name, vt_num);

	for (i = 0; i < vt_num; i++) {
		/* V-T表, 温度加了100, 是为了防止负数, 在这里要减去100恢复 */
		if ((i % TEMPREATURE_OFFSET) == 0) {
			vt_table[i] -= DTS_TEMP_OFFSET;
		}

		if (i < DTS_MAX_PRINT_NUM) {
			chg_dbg("node=%s[%d] value=%d", name, i, vt_table[i]);
		}
	}

	*p_vt = (struct volt_to_temp *)vt_table;
	/* V-T表2个表示一组 */
	*p_num = vt_num / VT_TABLE_GROUP_DATA_NUM;
}

static void chg_boot_para_init(struct device_node *dev_node)
{
	struct chg_configure *cfg = &g_boot_config;
	of_property_read_u32_array(dev_node, "display_mode", &(cfg->display_dev), 1);
	chg_err("display_mode %d", cfg->display_dev);
	if (cfg->display_dev == DISPLAY_DEVICE_LED) {
		of_property_read_u32_array(dev_node, "led_overtmp_type",
				  &(cfg->led_overtemp_type), 1);
		of_property_read_u32_array(dev_node, "over_temp_shutdown_show",
				  &(cfg->over_temp_shutdown_show), 1);
		of_property_read_u32_array(dev_node, "led_batt_err_type",
				  &(cfg->led_batt_err_type), 1);
		of_property_read_u32_array(dev_node, "led_lte_support",
				  &(cfg->led_lte_support), 1);
		of_property_read_u32_array(dev_node, "led_batt_support",
				  &(cfg->led_batt_support), 1);
		of_property_read_u32_array(dev_node, "led_breath_support",
				  &(cfg->led_breath_support), 1);
		of_property_read_u32_array(dev_node, "led_msg_support",
				  &(cfg->led_msg_support), 1);
	}
	of_property_read_u32_array(dev_node, "over_temp_show",
			  &(cfg->over_temp_show), 1);
	of_property_read_u32_array(dev_node, "trickle_current",
			  &(cfg->trickle_current), 1);
	of_property_read_u32_array(dev_node, "trickle_exit_volt",
			  (u32 *)(&(cfg->exit_boot_chg_volt)), 1);
	of_property_read_u32_array(dev_node, "use_hisi_code",
			  &(cfg->use_hisi_code), 1);
}

static void chg_charger_config_init(struct device_node *np)
{
	struct chg_configure *cfg = &g_boot_config;
	of_property_read_u32_array(np, "chip_en_gpio", (u32 *)(&(cfg->chip_en_gpio)), 1);
	of_property_read_u32_array(np, "cv_volt", &(cfg->cv_volt), 1);
}

static void chg_adc_para_init(struct device_node *np)
{
	struct chg_configure *cfg = &g_boot_config;
	of_property_read_u32_array(np, "batt_id_chan",
			  &(cfg->adc_para.batt_id_chan), 1);
	of_property_read_u32_array(np, "batt_volt_chan",
			  &(cfg->adc_para.batt_volt_chan), 1);
	of_property_read_u32_array(np, "batt_volt_division",
			  (u32 *)(&(cfg->adc_para.batt_volt_division[0])),
			  sizeof(cfg->adc_para.batt_volt_division) / sizeof(u32));
	of_property_read_u32_array(np, "batt_temp_chan",
			  &(cfg->adc_para.batt_temp_chan), 1);
}

static void chg_common_para_init(struct device_node *np)
{
	struct chg_configure *cfg = &g_boot_config;
	of_property_read_u32_array(np, "dpm_volt", &(cfg->dpm_volt), 1);
}

static void chg_batt_para_init(struct device_node *np)
{
	struct chg_configure *cfg = &g_boot_config;

	of_property_read_u32_array(np, "batt_volt_para", (u32 *)(&(cfg->power_on_volt)), 1);
	boot_parse_vt_table(np, "batt_temp_vt", &(cfg->batt_temp_vt),
			    &(cfg->batt_temp_vt_num));
}

static void chg_factory_para_init(struct device_node *np)
{
	struct chg_configure *cfg = &g_boot_config;
	of_property_read_u32_array(np, "batt_cali_volt", (u32 *)(&cfg->theory_volt),
			  sizeof(struct batt_volt_theory)/sizeof(u32));
}

u32 chg_support_extchg(void)
{
	return g_boot_config.extchg_enable;
}

s32 chg_get_poweron_volt(void)
{
	return g_boot_config.power_on_volt;
}

u32 chg_is_use_hisi_code(void)
{
	return g_boot_config.use_hisi_code;
}

const struct chg_configure *chg_configure_get(void)
{
	return &g_boot_config;
}
/* 使用了hiboot私有代码函数 这里是返回值类型 */
typedef enum {
    PMU_ERROR = -1,
    PMU_OK,
    PMU_DUMMY,
} pmu_err_id_e;



/* bsp_pmu_reg_write_mask写pmu寄存器, pmu_vbuse_sense_set 设置后确保在hiboot 中关机后，插入usb能启动*/
s32 pmu_vbuse_sense_set(void)
{
    u32 pmu_id = 0;
    u32 tmp_val = 0;
    u32 tmp_mask = 0x20;
    u32 vbus_sense_addr = 0x610;
    u32 len = 1;
    return bsp_pmu_reg_write_mask(pmu_id, vbus_sense_addr, len, (unsigned char*)&tmp_mask, (unsigned char*)&tmp_val);
}

void pmu_vbuse_sense_init(struct device_node *np)
{
    struct chg_configure *cfg = &g_boot_config;
    of_property_read_u32_array(np, "sw_power_off", &(cfg->sw_power_off), 1);
    if (cfg->sw_power_off) {
        if (PMU_OK != pmu_vbuse_sense_set()) {
            chg_err("pmu_vbuse_sense_set fail\n");
        } else {
             chg_err("pmu_vbuse_sense_set OK\n");
        }
    }
}

u32 chg_is_enable(struct device_node *np)
{
    u32 charge_enable = 0;

    of_property_read_u32_array(np, "charge_enable", &charge_enable, 1);
    chg_trace("charge_enable = %u\n", charge_enable);
    return charge_enable;
}

enum chg_configure_init_status chg_configure_is_done(void)
{
    return g_boot_config.chg_configure_done;
}

void set_chg_configure(enum chg_configure_init_status status)
{
    g_boot_config.chg_configure_done = status;
}

void chg_configure_init(void)
{
	struct device_node *node = NULL;
	node = of_find_compatible_node(KERNEL_DTB, NULL, NULL, "mbb,charge");
	if (node == NULL) {
		chg_err("[%s:%d]mbb,charge not find!\n", __FUNCTION__, __LINE__);
		return;
	}
	if (bsp_device_is_available(node) == FALSE) {
		chg_err("mbb,charge is disabled!");
		return;
	}

	pmu_vbuse_sense_init(node);

    if (!chg_is_enable(node)) {
        chg_trace("charge is disabled!\n");
        return;
    }

	chg_boot_para_init(node);
	chg_charger_config_init(node);
	chg_adc_para_init(node);
	chg_common_para_init(node);
	chg_batt_para_init(node);
	chg_factory_para_init(node);
    set_chg_configure(CHG_CFG_INIT_OK);
    return;
}

