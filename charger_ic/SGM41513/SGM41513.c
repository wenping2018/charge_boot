/*
 * Copyright (c) Custom Copyright 2020-2020. All rights reserved.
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

 /*
  * 该文件为原始项目SGM41513芯片驱动
  */
#include <stdint.h>
#include <charging_chip.h>
#include <chg_config.h>
#include <fdrv_i2c.h>
#include <bsp_pmu.h>

#define SGM41513_PN                         0x0
#define SGM41513A_PN                        0x1
#define SGM41513_IIC_ADDR                   0x1A

  /* Register 00h */
#define SGM41513_REG_00             0x00
#define REG00_ENHIZ_MASK            0x80
#define REG00_ENHIZ_SHIFT           7
#define REG00_HIZ_ENABLE            1
#define REG00_HIZ_DISABLE           0

#define REG00_EN_ICHG_MON_MASK          0x60
#define REG00_EN_ICHG_MON_SHIFT         5
#define REG00_EN_STAT_PIN0               0X00
#define REG00_EN_STAT_PIN1               0X01   //controlled by register only, no matter with charging state
#define REG00_EN_STAT_SET0               0X10
#define REG00_EN_STAT_SET1               0X11

#define REG00_IINLIM_MASK           0x1F
#define REG00_IINLIM_SHIFT          0
#define REG00_IINLIM_1600          0x10
#define REG00_IINLIM_800           0x8
#define REG00_IINLIM_400           0x4
#define REG00_IINLIM_200           0x2
#define REG00_IINLIM_100           0x1


/* Register 01h */
#define SGM41513_REG_01             0x01
#define REG01_PFM_DIS_MASK          0x80
#define REG01_PFM_DIS_SHIFT         7
#define REG01_PFM_ENABLE            0
#define REG01_PFM_DISABLE           1

#define REG01_WDT_RESET_MASK        0x40
#define REG01_WDT_RESET_SHIFT       6
#define REG01_WDT_RESET             1

#define REG01_OTG_CONFIG_MASK       0x20
#define REG01_OTG_CONFIG_SHIFT      5
#define REG01_OTG_ENABLE            1
#define REG01_OTG_DISABLE           0

#define REG01_CHG_CONFIG_MASK       0x10
#define REG01_CHG_CONFIG_SHIFT      4
#define REG01_CHG_DISABLE           0
#define REG01_CHG_ENABLE            1

#define REG01_SYS_MINV_MASK         0x0E
#define REG01_SYS_MINV_SHIFT        1

u32 SYS_MINV[] = { 2600, 2800, 3000, 3200, 3400, 3500, 3600, 3700 };


#define	REG01_MIN_VBAT_SEL_MASK     0x01
#define	REG01_MIN_VBAT_SEL_SHIFT    0
#define	REG01_MIN_VBAT_2V95         0
#define	REG01_MIN_VBAT_2V6         1


/* Register 0x02 */
#define SGM41513_REG_02              0x02
#define	REG02_BOOST_LIM_MASK        0x80
#define	REG02_BOOST_LIM_SHIFT       7
#define	REG02_BOOST_LIM_0P5A        0
#define	REG02_BOOST_LIM_1P2A        1

#define	REG02_Q1_FULLON_MASK        0x40
#define	REG02_Q1_FULLON_SHIFT       6
#define	REG02_Q1_FULLON_ENABLE      1
#define	REG02_Q1_FULLON_DISABLE     0

#define REG02_ICHG_MASK             0x3F
#define REG02_ICHG_SHIFT            0

u32 ICHG[] = { 0, 5, 10, 15, 20, 25, 30, 35, 40, 50, 60, 70, 80, 90, 100, 110,
                130, 150, 170, 190, 210, 230, 250, 270, 300, 330, 360, 390, 420, 450, 480, 510,
                540, 600, 660, 720, 780, 840, 900, 960, 1020, 1080, 1140, 1200, 1260, 1320, 1380, 1440,
                1500, 1620, 1720, 1860, 1980, 2100, 2220, 2340, 2460, 2580, 2700, 2820, 2940, 3000, 3100, 3200 };

/* Register 0x03 */
#define SGM41513_REG_03              0x03
#define REG03_IPRECHG_MASK          0xF0
#define REG03_IPRECHG_SHIFT         4
u32 IPRECHG[] = { 5, 10, 15, 20, 30, 40, 50, 60, 80, 100, 120, 140, 160, 180, 200, 240 };

#define REG03_ITERM_MASK            0x0F
#define REG03_ITERM_SHIFT           0
u32 ITERM[] = { 5, 10, 15, 20, 30, 40, 50, 60, 80, 100, 120, 140, 160, 180, 200, 240 };

/* Register 0x04 */
#define SGM41513_REG_04              0x04
#define REG04_VREG_MASK             0xF8
#define REG04_VREG_SHIFT            3
#define REG04_VREG_BASE             3856
#define REG04_VREG_LSB              32

#define	REG04_TOPOFF_TIMER_MASK     0x06
#define	REG04_TOPOFF_TIMER_SHIFT    1
#define	REG04_TOPOFF_TIMER_DISABLE  0
#define	REG04_TOPOFF_TIMER_15M      1
#define	REG04_TOPOFF_TIMER_30M      2
#define	REG04_TOPOFF_TIMER_45M      3


#define REG04_VRECHG_MASK           0x01
#define REG04_VRECHG_SHIFT          0
#define REG04_VRECHG_100MV          0
#define REG04_VRECHG_200MV          1

/* Register 0x05 */
#define SGM41513_REG_05              0x05
#define REG05_EN_TERM_MASK          0x80
#define REG05_EN_TERM_SHIFT         7
#define REG05_TERM_ENABLE           1
#define REG05_TERM_DISABLE          0

#define REG05_EN_ITERM_TIMER_MASK          0x40
#define REG05_EN_ITERM_TIMER_SHIFT         6
#define REG05_ITERM_TIMER_200MS           0
#define REG05_ITERM_TIMER_16MS          1

#define REG05_WDT_MASK              0x30
#define REG05_WDT_SHIFT             4
#define REG05_WDT_ENABLE            1
#define REG05_WDT_DISABLE           0
#define REG05_WDT_40S               1
#define REG05_WDT_80S               2
#define REG05_WDT_160S              3

#define REG05_EN_TIMER_MASK         0x08
#define REG05_EN_TIMER_SHIFT        3
#define REG05_CHG_TIMER_ENABLE      1
#define REG05_CHG_TIMER_DISABLE     0

#define REG05_CHG_TIMER_MASK        0x04
#define REG05_CHG_TIMER_SHIFT       2
#define REG05_CHG_TIMER_7HOURS      0
#define REG05_CHG_TIMER_16HOURS     1

#define	REG05_TREG_MASK             0x02
#define	REG05_TREG_SHIFT            1
#define	REG05_TREG_80C              0
#define	REG05_TREG_120C             1

#define REG05_JEITA_ISET_MASK       0x01
#define REG05_JEITA_ISET_SHIFT      0
#define REG05_JEITA_ISET_50PCT      0
#define REG05_JEITA_ISET_20PCT      1


/* Register 0x06 */
#define SGM41513_REG_06              0x06
#define	REG06_OVP_MASK              0xC0
#define	REG06_OVP_SHIFT             0x6
#define	REG06_OVP_5P5V              0
#define	REG06_OVP_6P5V              1
#define	REG06_OVP_10P5V             2
#define	REG06_OVP_14P0V             3

#define	REG06_BOOSTV_MASK           0x30
#define	REG06_BOOSTV_SHIFT          4
#define	REG06_BOOSTV_4P85V          0
#define	REG06_BOOSTV_5V             1
#define	REG06_BOOSTV_5P15V          2
#define	REG06_BOOSTV_5P3V           3

#define	REG06_VINDPM_MASK           0x0F
#define	REG06_VINDPM_SHIFT          0
#define	REG06_VINDPM_BASE           3900
#define	REG06_VINDPM_LSB            100

/* Register 0x07 */
#define SGM41513_REG_07              0x07
#define REG07_FORCE_DPDM_MASK       0x80
#define REG07_FORCE_DPDM_SHIFT      7
#define REG07_FORCE_DPDM            1

#define REG07_TMR2X_EN_MASK         0x40
#define REG07_TMR2X_EN_SHIFT        6
#define REG07_TMR2X_ENABLE          1
#define REG07_TMR2X_DISABLE         0

#define REG07_BATFET_DIS_MASK       0x20
#define REG07_BATFET_DIS_SHIFT      5
#define REG07_BATFET_OFF            1
#define REG07_BATFET_ON             0

#define REG07_JEITA_VSET_MASK       0x10
#define REG07_JEITA_VSET_SHIFT      4
#define REG07_JEITA_VSET_4100       0
#define REG07_JEITA_VSET_VREG       1

#define	REG07_BATFET_DLY_MASK       0x08
#define	REG07_BATFET_DLY_SHIFT      3
#define	REG07_BATFET_DLY_0S         0
#define	REG07_BATFET_DLY_10S        1

#define	REG07_BATFET_RST_EN_MASK    0x04
#define	REG07_BATFET_RST_EN_SHIFT   2
#define	REG07_BATFET_RST_DISABLE    0
#define	REG07_BATFET_RST_ENABLE     1

#define	REG07_VDPM_BAT_TRACK_MASK   0x03
#define	REG07_VDPM_BAT_TRACK_SHIFT  0
#define	REG07_VDPM_BAT_TRACK_DISABLE    0
#define	REG07_VDPM_BAT_TRACK_200MV  1
#define	REG07_VDPM_BAT_TRACK_250MV  2
#define	REG07_VDPM_BAT_TRACK_300MV  3

/* Register 0x08 */
#define SGM41513_REG_08             0x08
#define REG08_VBUS_STAT_MASK        0xE0
#define REG08_VBUS_STAT_SHIFT       5
#define REG08_VBUS_TYPE_NONE        0
#define REG08_VBUS_TYPE_USB_SDP     1
#define REG08_VBUS_TYPE_USB_CDP     2
#define REG08_VBUS_TYPE_ADAPTER     3
#define REG08_VBUS_TYPE_UN          5
#define REG08_VBUS_TYPE_NS          6
#define REG08_VBUS_TYPE_OTG         7

#define REG08_CHRG_STAT_MASK        0x18
#define REG08_CHRG_STAT_SHIFT       3
#define REG08_CHRG_STAT_IDLE        0
#define REG08_CHRG_STAT_PRECHG      1
#define REG08_CHRG_STAT_FASTCHG     2
#define REG08_CHRG_STAT_CHGDONE     3

#define REG08_PG_STAT_MASK          0x04
#define REG08_PG_STAT_SHIFT         2
#define REG08_POWER_GOOD            1

#define REG08_THERM_STAT_MASK       0x02
#define REG08_THERM_STAT_SHIFT      1

#define REG08_VSYS_STAT_MASK        0x01
#define REG08_VSYS_STAT_SHIFT       0
#define REG08_IN_VSYS_STAT          1


/* Register 0x09 */
#define SGM41513_REG_09              0x09
#define REG09_FAULT_WDT_MASK        0x80
#define REG09_FAULT_WDT_SHIFT       7
#define REG09_FAULT_WDT             1

#define REG09_FAULT_BOOST_MASK      0x40
#define REG09_FAULT_BOOST_SHIFT     6

#define REG09_FAULT_CHRG_MASK       0x30
#define REG09_FAULT_CHRG_SHIFT      4
#define REG09_FAULT_CHRG_NORMAL     0
#define REG09_FAULT_CHRG_INPUT      1
#define REG09_FAULT_CHRG_THERMAL    2
#define REG09_FAULT_CHRG_TIMER      3

#define REG09_FAULT_BAT_MASK        0x08
#define REG09_FAULT_BAT_SHIFT       3
#define	REG09_FAULT_BAT_OVP         1

#define REG09_FAULT_NTC_MASK        0x07
#define REG09_FAULT_NTC_SHIFT       0
#define	REG09_FAULT_NTC_NORMAL      0
#define REG09_FAULT_NTC_WARM        2
#define REG09_FAULT_NTC_COOL        3
#define REG09_FAULT_NTC_COLD        5
#define REG09_FAULT_NTC_HOT         6


/* Register 0x0A */
#define SGM41513_REG_0A              0x0A
#define	REG0A_VBUS_GD_MASK          0x80
#define	REG0A_VBUS_GD_SHIFT         7
#define	REG0A_VBUS_GD               1

#define	REG0A_VINDPM_STAT_MASK      0x40
#define	REG0A_VINDPM_STAT_SHIFT     6
#define	REG0A_VINDPM_ACTIVE         1

#define	REG0A_IINDPM_STAT_MASK      0x20
#define	REG0A_IINDPM_STAT_SHIFT     5
#define	REG0A_IINDPM_ACTIVE         1

#define	REG0A_TOPOFF_ACTIVE_MASK    0x08
#define	REG0A_TOPOFF_ACTIVE_SHIFT   3
#define	REG0A_TOPOFF_ACTIVE         1

#define	REG0A_ACOV_STAT_MASK        0x04
#define	REG0A_ACOV_STAT_SHIFT       2
#define	REG0A_ACOV_ACTIVE           1

#define	REG0A_VINDPM_INT_MASK       0x02
#define	REG0A_VINDPM_INT_SHIFT      1
#define	REG0A_VINDPM_INT_ENABLE     0
#define	REG0A_VINDPM_INT_DISABLE    1

#define	REG0A_IINDPM_INT_MASK       0x01
#define	REG0A_IINDPM_INT_SHIFT      0
#define	REG0A_IINDPM_INT_ENABLE     0
#define	REG0A_IINDPM_INT_DISABLE    1

#define	REG0A_INT_MASK_MASK         0x03
#define	REG0A_INT_MASK_SHIFT        0


#define	SGM41513_REG_0B              0x0B
#define	REG0B_REG_RESET_MASK        0x80
#define	REG0B_REG_RESET_SHIFT       7
#define	REG0B_REG_RESET             1

#define REG0B_PN_MASK               0x78
#define REG0B_PN_SHIFT              3

#define REG0B_DEV_REV_MASK          0x03
#define REG0B_DEV_REV_SHIFT         0

#define SGM41513_REG_0C              0x0C
#define REG0C_JEITA_VSET_L_MASK         0x80
#define REG0C_JEITA_VSET_L_SHIFT        0x7
#define REG0C_JEITA_VSET_L_4P1V          0x1

#define REG0C_JEITA_ISET_L_EN_MASK         0x40
#define REG0C_JEITA_ISET_L_EN_SHIFT        0x6
#define REG0C_JEITA_ISET_L_EN_4P1V          0x1

#define REG0C_JEITA_ISET_H_MASK         0x30
#define REG0C_JEITA_ISET_H_SHIFT        0x4
#define REG0C_JEITA_ISET_H_0PCT          0
#define REG0C_JEITA_ISET_H_20PCT          1
#define REG0C_JEITA_ISET_H_50PCT          2
#define REG0C_JEITA_ISET_H_100PCT          3

#define REG0C_JEITA_VT2_MASK         0x12
#define REG0C_JEITA_VT2_SHIFT        0x2
#define REG0C_JEITA_VT2_5P5C          0
#define REG0C_JEITA_VT2_10C          1
#define REG0C_JEITA_VT2_15C          2
#define REG0C_JEITA_VT2_20C          3


#define REG0C_JEITA_VT3_MASK         0x3
#define REG0C_JEITA_VT3_SHIFT        0x0
#define REG0C_JEITA_VT3_40C         0
#define REG0C_JEITA_VT3_44P5C          1
#define REG0C_JEITA_VT3_50P5C          2
#define REG0C_JEITA_VT3_54P5C          3

#define	SGM41513_REG_0D              0x0D
#define REG0D_EN_PUMPX_MASK         0x80
#define REG0D_EN_PUMPX_SHIFT        0x7
#define REG0D_EN_PUMPX_EN           0x1

#define REG0D_PUMPX_UP_MASK         0x40
#define REG0D_PUMPX_UP_SHIFT        0x6
#define REG0D_PUMPX_UP_EN           0x1

#define REG0D_PUMPX_DN_MASK         0x20
#define REG0D_PUMPX_DN_SHIFT        0x5
#define REG0D_PUMPX_DN_EN           0x1

#define REG0D_DP_VSET_MASK         0x18
#define REG0D_DP_VSET_SHIFT        0x3
#define REG0D_DP_VSET_HIZ           0
#define REG0D_DP_VSET_0V            1
#define REG0D_DP_VSET_0P6V           2
#define REG0D_DP_VSET_3P3V           3

#define REG0D_DM_VSET_MASK         0x6
#define REG0D_DM_VSET_SHIFT        0x1
#define REG0D_DM_VSET_HIZ           0
#define REG0D_DM_VSET_0V            1
#define REG0D_DM_VSET_0P6V           2
#define REG0D_DM_VSET_3P3V           3


#define	SGM41513_REG_0E                     0x0E
#define	REG0E_INPUT_DET_DONE_MASK          1
#define	REG0E_INPUT_DET_DONE_SHIFT         7

enum watchdog_t {
    WDT_DISABLE = 0,
    WDT_40S,
    WDT_80S,
    WDT_160S,
};

enum vboost {
    BOOSTV_4850 = 4850,
    BOOSTV_5000 = 5000,
    BOOSTV_5150 = 5150,
    BOOSTV_5300 = 5300,
};

enum iboost {
    BOOSTI_500 = 500,
    BOOSTI_1200 = 1200,
};

enum vac_ovp {
    VAC_OVP_5500 = 5500,
    VAC_OVP_6500 = 6500,
    VAC_OVP_10500 = 10500,
    VAC_OVP_14000 = 14000,
};

struct SGM41513_desc {
    int vindpm;
    int iindpm;
    int ichg;
    int vbat;
    int iprechg;
    int iterm;

    enum vboost boostv; // options are 4850,
    enum iboost boosti; // options are 500mA, 1200mA
    enum vac_ovp vacovp;
    int ict;
    //int ntc_pin_dis;
};

static struct SGM41513_desc default_desc = {
    .vindpm = 4500,
    .iindpm = 2000,
    .ichg = 2000,
    .vbat = 4200,
    .iprechg = 180,
    .iterm = 180,
    .boostv = BOOSTV_5000,
    .vacovp = VAC_OVP_14000,
    .ict = 3200,
    // .ntc_pin_dis = 1, 目前不配置
};

/*----------------------------------------------*
 * 全局变量                                     *
 *----------------------------------------------*/

static struct chg_chip* g_this_chip;

static s32 SGM41513_i2c_read(u8 reg, u8* pval)
{
    s32 ret;

    ret = chg_chip_i2c_read_byte(g_this_chip, reg);
    if (ret < 0) {
        chg_err("I2CR[0x%x] fail", reg);
        return ret;
    }
    /* I2C读取有效的数据只有一个字节，其余字节非有效数 */
    *pval = (u8)ret;
    return 0;
}

static s32 SGM41513_i2c_write(u8 reg, u8 val)
{
    s32 ret;

    ret = chg_chip_i2c_write_byte(g_this_chip, reg, val);
    if (ret < 0) {
        chg_err("I2CW[0x%x] = 0x%x fail", reg, val);
        return ret;
    }
    return 0;
}

static s32 SGM41513_reg_update_bits(uint8_t addr, uint8_t mask, uint8_t val)
{
    s32 ret;
    uint8_t reg_val;

    ret = SGM41513_i2c_read(addr, &reg_val);
    if (ret) {
        return -1;
    }

    reg_val &= ~mask;
    reg_val |= val;

    return SGM41513_i2c_write(addr, reg_val);
}

static s32 SGM41513_enable_charger(bool enable)
{
    uint8_t val = enable ? REG01_CHG_ENABLE : REG01_CHG_DISABLE;

    return SGM41513_reg_update_bits(SGM41513_REG_01, REG01_CHG_CONFIG_MASK,
        val << REG01_CHG_CONFIG_SHIFT);
}

static s32 SGM41513_reset_chip(void)
{
    uint8_t val = REG0B_REG_RESET << REG0B_REG_RESET_SHIFT;

    return SGM41513_reg_update_bits(SGM41513_REG_0B, REG0B_REG_RESET_MASK, val);
}

void SGM41513_i2c_reg_dump(void)
{
    uint8_t reg = 0;
    uint8_t reg_val = 0;
    int32_t ret = 0;
    uint8_t i;
    chg_info("READING !");
    for (i = 0; i < 0xF; i++) {
        reg = i;
        ret = SGM41513_i2c_read(reg, &reg_val);
        if (0 != ret) {
            chg_info("ERROR READING !");
            return;
        }
        chg_info("0x%x, value 0x%x\n", reg, reg_val);
    }
    chg_info("END!");
}

static s32 SGM41513_set_wdt(enum watchdog_t wdt)
{
    return SGM41513_reg_update_bits(SGM41513_REG_05, REG05_WDT_MASK, wdt << REG05_WDT_SHIFT);
}

static s32 SGM41513_set_prechg_current(uint32_t curr)
{
    uint8_t iprechg = 0;

    if (curr < IPRECHG[0]) {
        curr = IPRECHG[0];
    } else if (curr > IPRECHG[sizeof(IPRECHG) / sizeof(u32) - 1]) {
        curr = IPRECHG[sizeof(IPRECHG) / sizeof(u32) - 1];
    }

    chg_info("%dmA\n", curr);
    for (long unsigned int i = 0; i < sizeof(IPRECHG) / sizeof(u32) - 1; i++ )
    {
        if ((curr >= IPRECHG[i]) && (curr < IPRECHG[i + 1])) {
            iprechg = (uint8_t)i;
            continue;
        }
    }

    return SGM41513_reg_update_bits(SGM41513_REG_03, REG03_IPRECHG_MASK,
        iprechg << REG03_IPRECHG_SHIFT);
}

static s32 SGM41513_enable_term(bool enable)
{
    uint8_t val = enable ? REG05_TERM_ENABLE : REG05_TERM_DISABLE;
    return SGM41513_reg_update_bits(SGM41513_REG_05, REG05_EN_TERM_MASK,
        val << REG05_EN_TERM_SHIFT);
}

static s32 SGM41513_set_term_current(uint32_t curr)
{
    uint8_t iterm = 0;

    if (curr < ITERM[0]) {
        curr = ITERM[0];
    } else if (curr > ITERM[sizeof(ITERM) / sizeof(u32) - 1]) {
        curr = ITERM[sizeof(ITERM) / sizeof(u32) - 1];
    }

    chg_info("%dmA\n", curr);
    for (long unsigned int i = 0; i < sizeof(ITERM) / sizeof(u32) - 1; i++ )
    {
        if ((curr >= ITERM[i]) && (curr < ITERM[i + 1])) {
            iterm = (uint8_t)i;
            continue;
        }
    }

    return SGM41513_reg_update_bits(SGM41513_REG_03, REG03_ITERM_MASK,
        iterm << REG03_ITERM_SHIFT);
}

static s32 SGM41513_set_boost_voltage(int volt)
{
    uint8_t val;

    if (volt == BOOSTV_4850) {
        val = REG06_BOOSTV_4P85V;
    } else if (volt == BOOSTV_5150) {
        val = REG06_BOOSTV_5P15V;
    } else if (volt == BOOSTV_5300) {
        val = REG06_BOOSTV_5P3V;
    } else {
        val = REG06_BOOSTV_5V;
    }
    return SGM41513_reg_update_bits(SGM41513_REG_06, REG06_BOOSTV_MASK,
        val << REG06_BOOSTV_SHIFT);
}

static s32 SGM41513_set_boost_current(int curr)
{
    uint8_t val = REG02_BOOST_LIM_0P5A;

    if (curr == BOOSTI_1200) {
        val = REG02_BOOST_LIM_1P2A;
    }

    return SGM41513_reg_update_bits(SGM41513_REG_02, REG02_BOOST_LIM_MASK,
        val << REG02_BOOST_LIM_SHIFT);
}

static s32 SGM41513_set_acovp_threshold(int volt)
{
    uint8_t val;

    if (volt == VAC_OVP_14000)
        val = REG06_OVP_14P0V;
    else if (volt == VAC_OVP_10500)
        val = REG06_OVP_10P5V;
    else if (volt == VAC_OVP_6500)
        val = REG06_OVP_6P5V;
    else
        val = REG06_OVP_5P5V;

    return SGM41513_reg_update_bits(SGM41513_REG_06, REG06_OVP_MASK,
        val << REG06_OVP_SHIFT);
}

static s32 SGM41513_set_chargevolt(uint32_t volt)
{
    uint8_t val;

    if (volt < REG04_VREG_BASE) {
        volt = REG04_VREG_BASE;
    }
    else if (volt > 4624) {
        volt = 4624;
    }
    chg_info("%dmV\n", volt);

    val = (volt - REG04_VREG_BASE) / REG04_VREG_LSB;

    return SGM41513_reg_update_bits(SGM41513_REG_04, REG04_VREG_MASK,
        val << REG04_VREG_SHIFT);
}
/*
static s32 SGM41513_set_ntc_dis(uint32_t ntc_dis)
{
    uint8_t val = !!ntc_dis;

    return SGM41513_reg_update_bits(SGM41513_REG_0E, REG0E_NTC_DIS_MASK,
        val << REG0E_NTC_DIS_SHIFT);
}
*/
static s32 SGM41513_set_vindpm_track(int track_volt)
{
    uint8_t val = track_volt;
    return SGM41513_reg_update_bits(SGM41513_REG_07, REG07_VDPM_BAT_TRACK_MASK,
        val << REG07_VDPM_BAT_TRACK_SHIFT);
}

static s32 SGM41513_set_charge_current(uint32_t curr)
{
    uint8_t ichg = 0;
    if (curr > 3000) {
        curr = 3000;
    }

    chg_info("%dmA\n", curr);

    for (long unsigned int i = 0; i < sizeof(ICHG) / sizeof(u32) - 1; i++ )
    {
        if ((curr >= ICHG[i]) && (curr < ICHG[i + 1])) {
            ichg = (uint8_t)i;
            continue;
        }
    }

    return SGM41513_reg_update_bits(SGM41513_REG_02, REG02_ICHG_MASK, ichg << REG02_ICHG_SHIFT);
}

static int SGM41513_to_TEMP(int v)
{
    switch (v) {
    case 0b000: // 000 – Normal
        return 25;
    case 0b010: // 010 – TS Warm
        return 52;
    case 0b011: // 011 – TS Cool
        return 5;
    case 0b101: // 101 – TS Cold
        return -5;
    case 0b110: // 110 – TS Hot
        return 65;
    default:
        break;
    }
    return 0;
}

static int SGM41513_get_raw_temperature(void)
{
    int ret;
    uint8_t data;
    ret = SGM41513_i2c_read(SGM41513_REG_09, &data);
    if (!ret) {
        return SGM41513_to_TEMP((data & REG09_FAULT_NTC_MASK) >> REG09_FAULT_NTC_SHIFT);
    }

    return 0;
}

static int SGM41513_detect_device(void)
{
    int ret;
    uint8_t data;
    int pn_num;
    ret = SGM41513_i2c_read(SGM41513_REG_0B, &data);
    if (!ret) {
        pn_num = (data & REG0B_PN_MASK) >> REG0B_PN_SHIFT;
        if (pn_num == SGM41513_PN) {
            chg_info("find SGM41513, pn = %d\n", pn_num);
            return TRUE;
        }
        else if (pn_num == SGM41513A_PN) {
            chg_info(" SGM41513A or SGM41513D, pn = %d\n", pn_num);
            return TRUE;
        }
        else {
            return FALSE;
        }
    }

    return FALSE;
}

static int SGM41513_hw_init(void)
{
    int ret;

    ret = SGM41513_reset_chip();
    if (ret < 0)
        chg_info("Failed to reset registers(%d)\n", ret);

    ret = SGM41513_set_wdt(REG05_WDT_DISABLE);
    if (ret < 0)
        chg_info("Failed to disable wdt timer(%d)\n", ret);

    ret = SGM41513_set_prechg_current(default_desc.iprechg);
    if (ret < 0)
        chg_info("Failed to set prechg current(%d)\n", ret);

    ret = SGM41513_enable_term(TRUE);
    if (ret < 0)
        chg_info("Failed to enable termination(%d)\n", ret);

    ret = SGM41513_set_term_current(default_desc.iterm);
    if (ret < 0)
        chg_info("Failed to set termination current(%d)\n", ret);

    ret = SGM41513_set_boost_voltage(default_desc.boostv);
    if (ret < 0)
        chg_info("Failed to set boost voltage(%d)\n", ret);

    ret = SGM41513_set_boost_current(default_desc.boosti);
    if (ret < 0)
        chg_info("Failed to set boost current(%d)\n", ret);

    ret = SGM41513_set_acovp_threshold(default_desc.vacovp);
    if (ret < 0)
        chg_info("Failed to set acovp threshold(%d)\n", ret);

/*    ret = SGM41513_set_ntc_dis(default_desc.ntc_pin_dis);
    if (ret < 0)
        chg_info("Failed to set NTC DIS(%d)\n", ret); */

    ret = SGM41513_set_chargevolt(default_desc.vbat);
    if (ret < 0)
        chg_info("Failed to set charge volt(%d)\n", ret);

    ret = SGM41513_set_vindpm_track(REG07_VDPM_BAT_TRACK_300MV);
    if (ret < 0)
        chg_info("Failed to set vindpm track(%d)\n", ret);

    return ret;
}

static bool SGM41513_check_charger_present(void)
{
    // 这里检查vbus 作为充电在位标志 也可读取ic 中状态
    return ((1 == bsp_pmu_usb_state_get()) ? true : false);
}

static u32 SGM41513_chg_chip_init(void)
{
    int32_t ret_code = 0;
    static int s_chg_chip_init_flag = 0;

    chg_info("CHG_DRV: chg_chip_init \n ");

    if (0 == s_chg_chip_init_flag)
    {
        s_chg_chip_init_flag = 1;
    }
    else
    {
        return TRUE;
    }

    ret_code = bsp_i2c_slave_register(I2C_MASTER0, SGM41513_IIC_ADDR);
    if (ret_code != 0) {
        chg_info("register SGM41513_IIC_ADDR fail\n");
        return FALSE;
    }

    /* 在所有对充电IC操作之前，先获取当前的充电IC型号 */
    if (FALSE == SGM41513_detect_device()) {
        chg_info("CHG_DRV:chg_chip_init: Get Charge IC REV error, treat as SGM41513X.\n");
        return FALSE;
    }

    ret_code = SGM41513_hw_init();

    if (0 != ret_code) {
        chg_info("CHG_DRV:chg_chip_init: CHARGE INIT: ERRNO %d!\n", ret_code);
        return FALSE;
    } else {
        return TRUE;
    }
}

static s32 SGM41513_probe(struct chg_chip* chip)
{
    u32 ret_code;

    chg_dbg("chip %s probe", chip->name);
    // chg_chip_set_cd(1); 目前不使用enable gpio
    ret_code = SGM41513_chg_chip_init();
    if (ret_code != 1) {
        chg_trace("init fail %u", ret_code);
        return -1;
    }
    SGM41513_i2c_reg_dump();
    chg_trace("INIT SUCCESS");
    return 0;
}

static struct chg_chip_buck_charging g_SGM41513_chg_chip_operations = {
    .set_charge_cur = SGM41513_set_charge_current,
    .set_precharge_current = SGM41513_set_prechg_current,
    .set_term_current = SGM41513_set_term_current,
    .set_charge_enable = SGM41513_enable_charger,
    .set_charge_cv = SGM41513_set_chargevolt,
    .is_charger_present = SGM41513_check_charger_present,
    .get_raw_temperature = SGM41513_get_raw_temperature, /* 充电ic 获取NTC */
};

static struct chg_chip g_SGM41513_chg_chip = {
    .name = "SGM41513",
    .address = SGM41513_IIC_ADDR,
    .probe = SGM41513_probe,
    .operations = &g_SGM41513_chg_chip_operations,
};

s32 SGM41513_init(void)
{
    s32 ret;

    g_this_chip = &g_SGM41513_chg_chip;
    ret = chg_chip_register(&g_SGM41513_chg_chip);
    if (ret != 0) {
        chg_err("rt9466 chip register fail");
        return -1;
    }

    chg_info("chip register success");
    return 0;
}
