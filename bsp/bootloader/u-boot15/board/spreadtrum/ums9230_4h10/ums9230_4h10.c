/*
 * (C) Copyright 2014
 * David Feng <fenghua@phytium.com.cn>
 * Sharma Bhupesh <bhupesh.sharma@freescale.com>
 *
 * SPDX-License-Identifier:	GPL-2.0+
 */
#include <asm/io.h>
#include <asm/arch/sprd_reg.h>
#include <common.h>
#include <malloc.h>
#include <boot_mode.h>
#include <adi_hal_internal.h>
#include <chipram_env.h>
#include <sprd_adc.h>
#include <sprd_led.h>
#include <sprd_battery.h>
#include <sprd_direct_acc_prot.h>
#include <otp_helper.h>
#include <clk.h>
#include <soc/sprd/board.h>

#define ADC_CHANNEL_FOR_NV    3
#define WCN_GPIO	173
#ifdef ZCFG_MK_BATTERY_COMPATIBLE
#define BAT_GPIO	8
#endif

DECLARE_GLOBAL_DATA_PTR;
phys_size_t real_ram_size = 0x40000000;

phys_size_t get_real_ram_size(void)
{
        return real_ram_size;
}

void enable_global_clocks(void)
{
	u32 val;
        sci_glb_set(REG_AON_APB_APB_EB0, BIT_AON_APB_GPU_EB |
	BIT_AON_APB_MM_EB);
	val = sci_glb_read(REG_PMU_APB_PWR_STATUS_DBG_6);
	udelay(1000);
	while (val & BIT_PMU_APB_PD_MM_STATE(~0));
	sci_glb_set(REG_MM_AHB_AHB_EB, BIT_MM_AHB_CKG_EB);
}

static void thm_overheate_en(void)
{
	sci_glb_set(REG_AON_APB_OVERHEAT_CTRL,
		    BIT_AON_APB_THM0_OVERHEAT_ALARM_ADIE_EN |
		    BIT_AON_APB_THM1_OVERHEAT_ALARM_ADIE_EN |
		    BIT_AON_APB_THM2_OVERHEAT_ALARM_ADIE_EN );
}

extern void setup_chipram_env(void);
extern void usb_uart_mux_config(void);

int board_init(void)
{
	setup_chipram_env();
#ifndef CONFIG_FPGA
	gd->bd->bi_boot_params = PHYS_SDRAM_1 + 0x100;
#ifdef CONFIG_CLK
	clk_init();
#endif
	/*config serial console*/
#ifdef CONFIG_DM_SERIAL
	serial_init();
	console_init_f();
#endif
	ADI_init();
	/*FPGA forbiden*/
	misc_init();
	regulator_init();
	pmic_adc_Init();
	/*FPGA forbiden*/
	pin_init();
#ifdef CONFIG_USBPINMUX
	usb_uart_mux_config();
#endif
	sprd_eic_init();
	sprd_gpio_init();
	sprd_led_init();
	/*FPGA forbiden*/
	sprd_pmu_lowpower_init();
	TDPllRefConfig(1);
	enable_global_clocks();
	thm_overheate_en();
	/* ufs board need to close sindrv  */
	if (get_bootdevice() == BOOT_DEVICE_UFS) {
		sci_glb_clr(REG_AON_APB_MIPI_CSI_POWER_CTRL,
			    BIT_AON_APB_R2G_ANALOG_BB_TOP_SINDRV_ENA);
		sci_glb_set(REG_AON_APB_MIPI_CSI_POWER_CTRL,
			    BIT_AON_APB_ANALOG_BB_TOP_SINDRV_ENA_AUTO_EN);
	}
#endif
	return 0;
}
int dram_init(void)
{
#ifdef CONFIG_DDR_AUTO_DETECT
	ulong sdram_base = CONFIG_SYS_SDRAM_BASE;
	ulong sdram_size = 0;
	chipram_env_t * env = CHIPRAM_ENV_LOCATION;
	if (CHIPRAM_ENV_MAGIC != env->magic) {
		printf("Chipram magic wrong , ddr data may be broken\n");
		return 0;
	}

	real_ram_size = 0;

	if (env->cs_number == 1) {
		real_ram_size += env->cs0_size;
		debugf("dram cs0 size %x\n",env->cs0_size);
	} else if(env->cs_number == 2){
		real_ram_size += env->cs0_size;
		real_ram_size += env->cs1_size;
		debugf("dram cs0 size %x\ndram cs1 size %x\n",env->cs0_size, env->cs1_size);
	}

	//real_ram_size = get_ram_size((volatile void *)sdram_base, real_ram_size);
#else
	real_ram_size = REAL_SDRAM_SIZE;
#endif

	gd->ram_size = PHYS_SDRAM_1_SIZE;

	return 0;
}

#ifdef CONFIG_DUAL_DDR
void dram_init_banksize(void)
{
	gd->bd->bi_dram[0].start = PHYS_SDRAM_1;
	gd->bd->bi_dram[0].size = PHYS_SDRAM_1_SIZE;
	gd->bd->bi_dram[1].start = PHYS_SDRAM_2;
	gd->bd->bi_dram[1].size = PHYS_SDRAM_2_SIZE;
}
#endif


int misc_init_r(void)
{
	/*reserver for future use*/
	return 0;
}

static void battery_init(void)
{
	sprdchg_common_cfg();
#if defined(CONFIG_BQ2560X_CHARGE_IC)
    sprdchg_bq2560x_init();
#else defined(CONFIG_FAN54015_CHARGE_IC)
    sprdchg_fan54015_init();
#endif
	sprdbat_init();
}

int board_late_init(void)
{

 boot_mode_t boot_role;
        extern chipram_env_t* get_chipram_env(void);
        chipram_env_t* cr_env = get_chipram_env();
        boot_role = cr_env->mode;

	boot_pwr_check();

#if !defined(CONFIG_FPGA)
#ifdef CONFIG_NAND_BOOT
	//extern int nand_ubi_dev_init(void);
	nand_ubi_dev_init();
	debugf("nand ubi init OK!\n");
#endif
	battery_init();
	debugf("CHG init OK!\n");
#endif
	board_keypad_init();
	return 0;
}


CBOOT_FUNC s_boot_func_array[CHECK_BOOTMODE_FUN_NUM] = {
	/* 0 get mode from bat low*/
	get_mode_from_bat_low,
	/* 1 get mode from sysdump*/
	write_sysdump_before_boot_extend,
	/* 2 get mode from miscdata flag*/
	get_mode_from_miscdata_boot_flag,
	/* 3 get mode from file*/
	get_mode_from_file_extend,
	/* 4 get mode from watch dog*/
	get_mode_from_watchdog,
	/* 5 get mode from alarm register*/
	get_mode_from_alarm_register,
	/* 6 get mode from calibration detect*/
	get_mode_from_pctool,
	/* 7 get mode from charger*/
	get_mode_from_charger,
	/* 8 get mode from keypad*/
	get_mode_from_keypad,
	/* 9 get mode from gpio*/
	get_mode_from_gpio_extend,

	0
};



void board_boot_mode_regist(CBOOT_MODE_ENTRY *array)
{
	MODE_REGIST(CMD_NORMAL_MODE, normal_mode);
	MODE_REGIST(CMD_RECOVERY_MODE, recovery_mode);
	MODE_REGIST(CMD_FASTBOOT_MODE, fastboot_mode);
	MODE_REGIST(CMD_WATCHDOG_REBOOT, watchdog_mode);
	MODE_REGIST(CMD_AP_WATCHDOG_REBOOT, ap_watchdog_mode);
	MODE_REGIST(CMD_UNKNOW_REBOOT_MODE, unknow_reboot_mode);
	MODE_REGIST(CMD_PANIC_REBOOT, panic_reboot_mode);
	MODE_REGIST(CMD_AUTODLOADER_REBOOT, autodloader_mode);
	MODE_REGIST(CMD_SPECIAL_MODE, special_mode);
	MODE_REGIST(CMD_CHARGE_MODE, charge_mode);
	MODE_REGIST(CMD_ENGTEST_MODE,engtest_mode);
	/*MODE_REGIST(CMD_FACTORYTEST_MODE, factorytest_mode);*/
	MODE_REGIST(CMD_CALIBRATION_MODE, calibration_mode);
	MODE_REGIST(CMD_EXT_RSTN_REBOOT_MODE, normal_mode);
	MODE_REGIST(CMD_IQ_REBOOT_MODE, iq_mode);
	MODE_REGIST(CMD_ALARM_MODE, alarm_mode);
	MODE_REGIST(CMD_SPRDISK_MODE, sprdisk_mode);
	MODE_REGIST(CMD_AUTOTEST_MODE, autotest_mode);
	MODE_REGIST(CMD_APKMMI_MODE, apkmmi_mode);
	MODE_REGIST(CMD_UPT_MODE, upt_mode);
	MODE_REGIST(CMD_ABNORMAL_REBOOT_MODE, abnormal_reboot_mode);
	return ;
}

static const int wcn_crystal_type[] = {
	0,/*TCXO*/
	1/*TSX*/
};

extern int sprd_gpio_request(struct gpio_chip *chip, unsigned offset);
extern int sprd_gpio_direction_input(struct gpio_chip *chip, unsigned offset);
extern int sprd_gpio_get(struct gpio_chip *chip, unsigned offset);

static unsigned int gpio_state(unsigned int GPIO_NUM)
{
	int value = 0 ;

	sprd_gpio_request(NULL, GPIO_NUM);
	sprd_gpio_direction_input(NULL, GPIO_NUM);
	value = sprd_gpio_get(NULL,GPIO_NUM);

	return value > 0;
}

static int get_wcnid(void)
{
	unsigned int gpio_val = 0;

	gpio_val |= 1;////gpio_state(WCN_GPIO); modify by jinq @20220511

	return gpio_val;
}

/* Return wcn crystal type */
int sprd_get_wcn_crystal(void)
{
	int id = get_wcnid();

	return wcn_crystal_type[id];
}

#ifdef  ZCFG_MK_BATTERY_COMPATIBLE
/*return gpio for BAT_ID, 0 for YOUTELI, 1 for GAOYUAN*/
int sprd_get_batid(void)
{
	unsigned int gpio_val = 0;
	gpio_val = gpio_state(BAT_GPIO);
	return gpio_val;
}
#endif

static const int adc2deltanv_table[] = {
	-1, /* reserved */
	-1, /* reserved */
	-1, /* reserved */
	4, /* hw_ver04.nv */
	3, /* hw_ver03.nv */
	2, /* hw_ver02.nv */
	1, /* hw_ver01.nv */
	0 /* hw_ver00.nv */
};

static int get_adc_value_board(int channel)
{
	int adc_value = 0,vol= 0 ,level= 0;
	char buf[32];
	adc_value = pmic_adc_get_value_by_isen(channel,0,15,2000);
	vol = sprd_chan_small_adc_to_vol(channel, 0 , 0 ,adc_value);
	debugf("The voltage is = %d\n",vol);

	if (vol <= 0 || vol >= 1200) {
		errorf("vol is out of ranger [0~1200]\n");
		return -1;
	}

	if (vol >= 9 && vol <= 31)
		level = 0;
	if (vol >= 180 && vol <= 220)
		level = 1;
	if (vol >= 275 && vol <= 325)
		level = 2;
	if (vol >= 446 && vol <= 514)
		level = 3;
	if (vol >= 560 && vol <= 640)
		level = 4;
	if (vol >= 731 && vol <= 829)
		level = 5;
	if (vol >= 883 && vol <= 997)
		level = 6;
	if (vol >= 1054 && vol <= 1186)
		level = 7;

	debugf("level = %d\n",level);

	if(level < 0 || level > 7) {
		errorf("Adc value of rf band if is wrong, the rfboard.id will be set to -1\n");
		return -1;
	}

	memset(buf, 0, 32);
	if (common_raw_read("miscdata", (uint64_t)MISCDATA_SKU_ID_DATA_LEN, MISCDATA_SKU_ID_BASE, buf)){	    
		errorf("read hmd sku id data error from miscdata...\n");
	//	return -1;
	}
	if(strcmp(buf, "600WV") == 0){	
		if(level == 7){
			errorf("get_adc_value_board:sku1---->sku3 ...\n");
			level = 4;
		}
		if(level == 6){
			errorf("get_adc_value_board:sku2---->sku4 ...\n");
			level = 3;
		}
	}
	return adc2deltanv_table[level];
}

static int get_adc_value_board_real(int channel)
{
	int adc_value = 0,vol= 0 ,level= 0;
	char buf[32];
	adc_value = pmic_adc_get_value_by_isen(channel,0,15,2000);
	vol = sprd_chan_small_adc_to_vol(channel, 0 , 0 ,adc_value);
	debugf("The real voltage is = %d\n",vol);

	if (vol <= 0 || vol >= 1200) {
		errorf("vol is out of ranger [0~1200]\n");
		return -1;
	}

	if (vol >= 9 && vol <= 31)
		level = 0;
	if (vol >= 180 && vol <= 220)
		level = 1;
	if (vol >= 275 && vol <= 325)
		level = 2;
	if (vol >= 446 && vol <= 514)
		level = 3;
	if (vol >= 560 && vol <= 640)
		level = 4;
	if (vol >= 731 && vol <= 829)
		level = 5;
	if (vol >= 883 && vol <= 997)
		level = 6;
	if (vol >= 1054 && vol <= 1186)
		level = 7;

	debugf("real level = %d\n",level);

	if(level < 0 || level > 7) {
		errorf("Adc value of rf band if is wrong, the rfboard.id will be set to -1\n");
		return -1;
	}
	return adc2deltanv_table[level];
}

/* Return rf band info */
int sprd_get_bandinfo(void)
{
	unsigned int adc_val = 0;

	adc_val = get_adc_value_board(ADC_CHANNEL_FOR_NV);
	debugf("rfboard.id = %d\n", adc_val);

	return adc_val;
}

int sprd_get_bandinfo_real(void)
{
	unsigned int adc_val = 0;

	adc_val = get_adc_value_board_real(ADC_CHANNEL_FOR_NV);
	debugf("real rfboard.id = %d\n", adc_val);

	return adc_val;
}

/* check wifi only thought adc by jinq */
int sprd_get_wifi_mode(void)
{
	int boardid = 0;
/*modified according to the actual hardware*/
	boardid = get_adc_value_board(ADC_CHANNEL_FOR_NV);
	if (boardid == 2) {  //Resistance 39 ohms
		return 1;
	} else {
		return 0;
	}

}


/* check data only thought adc/gpio */
int sprd_get_data_mode(void)
{
	#if 0//def CONFIG_HMD_ONE_IMAGE
	char buf[32];
	memset(buf, 0, 32);
	if (common_raw_read("miscdata", (uint64_t)MISCDATA_SKU_ID_DATA_LEN, MISCDATA_SKU_ID_BASE, buf)){	    
		errorf("read hmd sku id data error from miscdata...\n");
	//	return -1;
	}
	if(strcmp(buf, "600WV") == 0){	
		errorf("sprd_get_data_mode:sku 600WV , so need call ...\n");
		return 0;
	}
	#endif
	int boardid = 0;
	boardid = get_adc_value_board(ADC_CHANNEL_FOR_NV);
	if ((boardid == 0)||(boardid == 1)) {
		return 1;
	} else {
		return 0;
	}
}


/* check sim options thought adc by jinq */
char sprd_get_sim(void)
{
	#if 0//def CONFIG_HMD_ONE_IMAGE
	char buf[32];
	memset(buf, 0, 32);
	if (common_raw_read("miscdata", (uint64_t)MISCDATA_SKU_ID_DATA_LEN, MISCDATA_SKU_ID_BASE, buf)){	    
		errorf("read hmd sku id data error from miscdata...\n");
	//	return -1;
	}
	if(strcmp(buf, "600WV") == 0){	
		errorf("sprd_get_sim:sku 600WV , so need call ...\n");
		return 1;
	}
	#endif
	int boardid = 0;
/*modified according to the actual hardware*/
	boardid = get_adc_value_board(ADC_CHANNEL_FOR_NV);
	if ((boardid == 0)||(boardid == 1)||(boardid == 3)||(boardid == 4)) {
	//if ((boardid == 3)||(boardid == 4)) {
		return 1;
	} else {
		return 0;
	}
}
