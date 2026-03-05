/*
 *MISCDATA_DEF_H - use field defined on partition of 'miscdata'
 *
 *  Copyright (C) 2021 Unisoc Communications Inc.
 *  History:
 *      Tue Feb 9 10:10:36 2021 zhenxiong.lai
 *      Description
 *        
 */

#ifndef __MISCDATA_DEF_H__
#define __MISCDATA_DEF_H__

/*
 *Verified Boot功能
 *(8K~8K+512)
 *uboot读取miscdata专用
 *(9K~9K+1K) 配置uboot读取loglevel用          	9K~9K+32
 *           配置uboot读取开机模式信息用      			9K+32~9K+64
 *           存放sysdump 开关用         	    	9K+64~9K+288
 *           uboot读取flag专用                  9k+288~9k+352
 *           uboot读取selinux权限检查开关     		9k+352~9k+383
 *           存储虚拟board id用于匹配dtbo     		9k+384~9k+388
 *           下载时获取手机里的版本号用       			9K+512~9K+768
 *           uboot保存时间戳物料判定用        		9K+768~9K+800
 *           记录watchdog使能菜单           		9K+800~9K+832
 *客户自定义区
 *768K- 1024K
 */
#define MISCDATA_VERIFIED_BOOT		(8 * 1024)
#define PDT_INFO_LOCK_FLAG_OFFSET 	(MISCDATA_VERIFIED_BOOT)

/** UBOOT 专用区域 */
#define MISCDATA_UBOOT_BASE			(9 * 1024)

/* loglevel */
#define DEBUG_INFO_OFFSET			MISCDATA_UBOOT_BASE
#define DEBUG_INFO_LEN    			(32)

/* first mode */
#define SET_FIRST_MODE_MAGIC 		(0x53464d00)
#define SET_FIRST_MODE_OFFSET 		(MISCDATA_UBOOT_BASE + 32)
#define SET_FIRST_MDOE_LEN 			(0x4)

/* virtual board id */
#define SET_VIRTUAL_BOARD_ID_MAGIC	(0x5AA50000)
#define SET_VIRTUAL_BOARD_ID_OFFSET	(MISCDATA_UBOOT_BASE + 384)
#define SET_VIRTUAL_BOARD_ID_LEN	(0x4)

/* core0 startup flag */
#define CORE_STARTUP_FLAG_OFFSET	(MISCDATA_UBOOT_BASE + 388)
#define CORE_STARTUP_FLAG_LEN		(0x2)

/* mode startup block flags */
#define STARTUP_BLOCK_FLAG_OFFSET	(MISCDATA_UBOOT_BASE + 390)
#define STARTUP_BLOCK_FLAG_LEN		(0x4)

/*wdt enable flags */
#define WDTEN_MAGIC			(0xe551)
#define WDTEN_DATA_OFFSET		(MISCDATA_UBOOT_BASE + 800)
#define WDTEN_DATA_LEN			(0x20)

/*deepsleep wdt enable flags */
#define DSWDTEN_DATA_OFFSET             (MISCDATA_UBOOT_BASE + 832)
#define DSWDTEN_DATA_LEN		(0x20)

/* sysdump */
#define MISCDATA_DUMP_DATA_START 	 (9 * 1024 + 64)///fixme
#define FULLDUMP_PARTITION_MAGIC_LEN (10)


/* usr base */
#define MISCDATA_USR_BASE  		(512 * 1024)

/* ADC数据存储 */
#define ADC_DATA_OFFSET  		(MISCDATA_USR_BASE)
#define ADC_DATA_START  		(ADC_DATA_OFFSET)

/* 保存pac的创建时间 */
#define DATETIME_OFFSET 		(MISCDATA_USR_BASE + 5120)
#define DATETIME_LEN			(0x400)

#if defined(CONFIG_HMD_ONE_IMAGE)||defined(CONFIG_HMD_FASTBOOT)
/* HMD 普通分区 */
/*跟Simlock解锁码有关，写入的数据类型待确认（目前了解一个32字节字符串）*/
#define MISCDATA_GUID_BASE									(768*1024)
#define MISCDATA_GUID_DATA_LEN							(32)

#define MISCDATA_ZEROFLAG_BASE   (MISCDATA_GUID_BASE + MISCDATA_GUID_DATA_LEN)
#define MISCDATA_ZEROFLAG_DATA_LEN   (1)

#define MISCDATA_BLOCK_FASTBOOT_BASE			(MISCDATA_ZEROFLAG_BASE + MISCDATA_ZEROFLAG_DATA_LEN)
#define MISCDATA_BLOCK_FASTBOOT_DATA_LEN			(1)
#define MISCDATA_BLOCK_FASTBOOT_FLAG			"1"

#define MISCDATA_BLOCK_FACTORY_RESET_BASE		(MISCDATA_BLOCK_FASTBOOT_BASE + MISCDATA_BLOCK_FASTBOOT_DATA_LEN)
#define MISCDATA_BLOCK_FACTORY_RESET_DATA_LEN		(1)
#define MISCDATA_BLOCK_FACTORY_RESET_FLAG		"1"

#define MISCDATA_POWP_BASE  (MISCDATA_BLOCK_FACTORY_RESET_BASE + MISCDATA_BLOCK_FACTORY_RESET_DATA_LEN)
#define MISCDATA_POWP_DATA_LEN     (300)

#define MISCDATA_POWPFLAG_BASE   (MISCDATA_POWP_BASE + MISCDATA_POWP_DATA_LEN)
#define MISCDATA_POWPFLAG_DATA_LEN   (1)

#define MISCDATA_EDL_BASE	     (MISCDATA_POWPFLAG_BASE + MISCDATA_POWPFLAG_DATA_LEN)
#define MISCDATA_EDL_DATA_LEN	     (1)

/* off-mode-charge flag */
#define MISCDATA_OFF_MODE_CHARGE_FLAG_BASE     (MISCDATA_EDL_BASE + MISCDATA_EDL_DATA_LEN)
#define MISCDATA_OFF_MODE_CHARGE_FLAG_DATA_LEN        (1)

/* hmd_off_mode_charge flag */
#define MISCDATA_HMD_OFF_MODE_CHARGE_FLAG_BASE     (MISCDATA_OFF_MODE_CHARGE_FLAG_BASE + MISCDATA_OFF_MODE_CHARGE_FLAG_DATA_LEN)
#define MISCDATA_HMD_OFF_MODE_CHARGE_FLAG_DATA_LEN        (1)

/* System Property ro.boot.factoryresettime: the timestamp of last factory reset. e.g.  1600122249577 */
#define MISCDATA_HMD_FACTORY_RESET_TIME_FLAG_BASE     (MISCDATA_HMD_OFF_MODE_CHARGE_FLAG_BASE + MISCDATA_HMD_OFF_MODE_CHARGE_FLAG_DATA_LEN)
#define MISCDATA_HMD_FACTORY_RESET_TIME_FLAG_DATA_LEN        (14)

/* hmd_block_factory_reset flag */
#define MISCDATA_HMD_BLOCK_FACTORY_RESET_FLAG_BASE     (MISCDATA_HMD_FACTORY_RESET_TIME_FLAG_BASE + MISCDATA_HMD_FACTORY_RESET_TIME_FLAG_DATA_LEN)
#define MISCDATA_HMD_BLOCK_FACTORY_RESET_FLAG_DATA_LEN        (1)

/* hmd_block_download_mode flag */
#define MISCDATA_HMD_BLOCK_DOWNLOAD_MODE_FLAG_BASE     (MISCDATA_HMD_BLOCK_FACTORY_RESET_FLAG_BASE + MISCDATA_HMD_BLOCK_FACTORY_RESET_FLAG_DATA_LEN)
#define MISCDATA_HMD_BLOCK_DOWNLOAD_MODE_FLAG_DATA_LEN        (1)

/* hmd_lock_status flag */
#define MISCDATA_HMD_LOCK_STATUS_FLAG_BASE     (MISCDATA_HMD_BLOCK_DOWNLOAD_MODE_FLAG_BASE + MISCDATA_HMD_BLOCK_DOWNLOAD_MODE_FLAG_DATA_LEN)
#define MISCDATA_HMD_LOCK_STATUS_FLAG_DATA_LEN        (1024)

/* hmd fastboot down flag */
#define MISCDATA_HMD_FASTBOOT_SALE_DOWNLOAD_MODE     (MISCDATA_HMD_LOCK_STATUS_FLAG_BASE + MISCDATA_HMD_LOCK_STATUS_FLAG_DATA_LEN)
#define MISCDATA_HMD_FASTBOOT_SALE_DOWNLOAD_MODE_DATA_LEN     (1)

/* HMD POWP分区 */
/*SW SKU ID：数据长度32字节，例"600WW"*/
#define MISCDATA_SKU_ID_BASE								(5*1024*1024)//EMMC 16M address(0~1M GPT, 1~11M prodnv, 12~23M miscdata)(8M alignment)
#define MISCDATA_SKU_ID_DATA_LEN						(12)

/*Wallpaper ID：数据长度32字节，例："0x1"*/
#define MISCDATA_WALLPAPER_ID_BASE					(MISCDATA_SKU_ID_BASE + MISCDATA_SKU_ID_DATA_LEN)
#define MISCDATA_WALLPAPER_ID_DATA_LEN			(1)
/*TA code:  数据长度32字节，例："TA-1399"*/
#define MISCDATA_TA_CODE_BASE								(MISCDATA_WALLPAPER_ID_BASE + MISCDATA_WALLPAPER_ID_DATA_LEN)
#define MISCDATA_TA_CODE_DATA_LEN						(32)
/* hef flag */
#define MISCDATA_HEF_FLAG_BASE     (MISCDATA_TA_CODE_BASE + MISCDATA_TA_CODE_DATA_LEN)
#define MISCDATA_HEF_FLAG_DATA_LEN        (5)


/*0~63	PHONE SN     size of SP09=256,SP15=504 */
#define MISCDATA_PHONE_SN_BASE	(MISCDATA_HEF_FLAG_BASE + MISCDATA_HEF_FLAG_DATA_LEN)
#define MISCDATA_PHONE_SN_DATA_LEN	(504)

/* cali mode flag */
#define MISCDATA_CALI_FLAG_BASE     (MISCDATA_PHONE_SN_BASE + MISCDATA_PHONE_SN_DATA_LEN)
#define MISCDATA_CALI_FLAG_DATA_LEN        (1)


#define READ_MMC_LEN_AUTO -1
#endif

#ifdef CONFIG_HMD_FASTBOOT
/*---------------XX  自定义区 768K- 1024K-----------------*/

//#define CUSTOM_NV_BASE	(768*1024)

//#define READ_MMC_LEN_AUTO -1

/*29~40	SKUID	NOKIA项目例如："600EEA", "600WW"*/
//#define MISCDATA_SKUID_OFFSET	29
//#define MISCDATA_SKUID_LEN	12
//#define MISCDATA_SKUID_ADDR	(CUSTOM_NV_BASE + MISCDATA_SKUID_OFFSET)

/* NOTE:  base addr (768*1024) */
//#define    XX_PCBA_CURRENT_TEST   19
//#define    XX_WHOLE_CURRENT_TEST    20
//#define    XX_COUPLED_TEST    21
//#define    XX_RUNIN_START    22
//#define    XX_RUNIN_TEST_TIME    25
//#define    XX_HW_VERSION    26
//#define    XX_SUM_CODE_SWITCH    28
//#define    XX_SIMSLOT_OFFSET    41
//#define    XX_SIMSLOT_LEN    8    // 12
//#define    XX_COUNTRY_CODE    53
//#define    XX_COUNTRY_CODE_LEN    32
//#define    XX_ZEROFLAG_OFFSET   461
//#define    XX_ZEROFLAG_LEN   1
//#define    XX_RESERVED    85

//#define BLOCK_FASTBOOT_MODE_OFFSET	460
//#define BLOCK_FASTBOOT_LEN			1
//#define BLOCK_FASTBOOT_ADDR			(CUSTOM_NV_BASE + BLOCK_FASTBOOT_MODE_OFFSET)
//#define BLOCK_FASTBOOT_FLAG			"1"

//#define BLOCK_FACTORY_RESET_OFFSET  459
//#define BLOCK_FACTORY_RESET_LEN		1
//#define BLOCK_FACTORY_RESET_ADDR	(CUSTOM_NV_BASE + BLOCK_FACTORY_RESET_OFFSET)
//#define BLOCK_FACTORY_RESET_FLAG	"1"

//#define XX_POWP_OFFSET  (770*1024)
//#define XX_POWP_LEN     300


//#define MISCDATA_COLORID_OFFSET	27
//#define MISCDATA_COLORID_LEN	     1
//#define MISCDATA_COLORID_ADDR	     (CUSTOM_NV_BASE + MISCDATA_COLORID_OFFSET)

//#define MISCDATA_EDL_OFFSET	     774
//#define MISCDATA_EDL_LEN	     1
//#define MISCDATA_EDL_ADDR	     (CUSTOM_NV_BASE + MISCDATA_EDL_OFFSET)


int oem_repair_read_mmc_ex(const char *type,unsigned char *buf,int len);
int oem_repair_write_mmc_ex(const char *type,unsigned char *buf);
#endif
#endif /* __MISCDATA_DEF_H__ */

