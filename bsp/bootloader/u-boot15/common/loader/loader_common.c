#include "loader_common.h"
#include <mmc.h>
#include <fat.h>
#if defined(CONFIG_OF_LIBFDT)
#include <libfdt.h>
#include <fdt_support.h>
#endif
#include <sprd_common_rw.h>
#include <linux/usb/usb_uboot.h>

#ifdef CONFIG_MINI_TRUSTZONE
#include "trustzone_def.h"
#endif

#ifdef CONFIG_MEM_LAYOUT_DECOUPLING
#include "cp_mem_decoupling.h"
#endif
#include "sprd_cpcmdline.h"
#include <asm/arch/sprd_reg.h>
#include <hwfeature.h>
#ifdef CONFIG_HMD_FASTBOOT
#include<protect_data_def.h>
#endif

#include "soc/sprd/board.h"
#ifdef ZCFG_KEY_VOLUME_DOWN_USE_EXTINT
#include <asm/io.h>
#include <asm/arch/pinmap.h>
#endif

#define DECOUPLING_INFO_PARTITION "modem"
#ifdef CONFIG_SUPPORT_NR
#define DECOUPLING_INFO_PARTITION_NRPHY "nrphy"
#define DECOUPLING_INFO_PARTITION_V3PHY "v3phy"
#define DECOUPLING_INFO_PARTITION_PHY "phy"
#endif
#ifdef CONFIG_HMD_FASTBOOT
#define XX_IMEI_LEN  15
char g_imei1_number[XX_IMEI_LEN];
char g_imei2_number[XX_IMEI_LEN];
#endif
unsigned char raw_header[8192];
unsigned int g_charger_mode = 0;
char serial_number_to_transfer[SP15_MAX_SN_LEN];

extern int charger_connected(void);
extern void modem_entry(void);
extern char *bootcause_cmdline;
extern char *pwroffcause_cmdline;
int g_res_spbootcode_info = 0;
#ifdef CONFIG_HMD_FASTBOOT
//TODO
//extern int hardware_level;
int hardware_level=1;
#endif

#ifdef CONFIG_TIME_STATISTIC
extern u32 tuboot_s;
extern u32 tuboot_e;
#endif
#ifdef CONFIG_EMMC_WP
extern int g_part_protected;
#endif


unsigned short calc_checksum(unsigned char *dat, unsigned long len)
{
	unsigned short num = 0;
	unsigned long chkSum = 0;
	while (len > 1) {
		num = (unsigned short)(*dat);
		dat++;
		num |= (((unsigned short)(*dat)) << 8);
		dat++;
		chkSum += (unsigned long)num;
		len -= 2;
	}
	if (len) {
		chkSum += *dat;
	}
	chkSum = (chkSum >> 16) + (chkSum & 0xffff);
	chkSum += (chkSum >> 16);
	return (~chkSum);
}

unsigned char _chkNVEcc(uint8_t *buf, uint64_t size, uint32_t checksum)
{
	uint16_t crc;

	crc = calc_checksum(buf, (unsigned long)size);
	debugf("_chkNVEcc calcout 0x%x, org 0x%x\n", crc, (uint16_t)checksum);
	return (crc == (uint16_t) checksum);
}

#ifdef CONFIG_HMD_FASTBOOT
#define TEST_IMEI_DATA  0   // use test verify IMEI

#if TEST_IMEI_DATA
unsigned char test_imei_buf[]={0xa7,0x5c,0xf3,0xe4,0x3f,0x48,0x6c,0x36,0x82,0xc0,0xa3,0xa1,0xe4,0x85,0xcd,0x60,
	0xfe,0x27,0xab,0xfd,0x52,0x1a,0x6a,0x5d,0x35,0x1b,0x52,0xce,0x21,0x19,0x7c,0x7d,
	0x00,0xaa,0x48,0x44,0xe7,0x71,0xed,0x60,0xac,0x4a,0x7d,0x02,0xd7,0x5a,0x4f,0xe0,
	0xe6,0xeb,0xa2,0x5f,0x8a,0xa2,0xd5,0x45,0xd0,0x90,0x8b,0x51,0x4e,0xd5,0xa0,0xd2};
#endif

void debugPrintf_Hex(const unsigned char *inBuf, int inLen, const char *cInfo)
{
    int i=0;
    printf("\n============= %s =============\n",cInfo);
    printf("inLen = %d \n",inLen);
    for (i = 0; i < inLen; i++) {
        if((0 == (i%16)) && (0 != i)) printf("\n");
        printf("%02x,",*(inBuf+i));
    }
    printf("\n============= %s =============\n",cInfo);
}

static int fb_verify_imei(unsigned char *encrypt_data, char *imeiNo)
{
    int ret = -1;
    int32_t length = -1;
    unsigned char revice_raw_data[16] = {0};
    unsigned char pub_E[4] = {0x00, 0x01, 0x00, 0x01};

 #if defined  XXX
    unsigned char mod_N[256] =
		{0x94,0x4e,0xdb,0x6f,0x37,0xdb,0x69,0xc9,0xb4,0x88,0x23,0xa8,0x50,0x11,0x35,0x27,
		0x27,0x24,0x8b,0x21,0x64,0x35,0x35,0x99,0x53,0x35,0xbf,0xd1,0x75,0xa3,0x4d,0xc9,
		0xbf,0x11,0xf2,0x33,0x1b,0xad,0x46,0x7b,0x7f,0xfc,0x20,0x7b,0x79,0xed,0xe2,0x41};

#elif defined YYY
    unsigned char mod_N[256] =
		{0xb1,0xec,0xb3,0xc3,0x1b,0x6f,0x0f,0xa9,0x8d,0x3c,0x34,0xbb,0x50,0x9c,0xac,0xcb,
		0x83,0x8a,0xa1,0x25,0x12,0x4f,0x1b,0x53,0x3f,0x0c,0xb9,0x5b,0x75,0x0c,0xf1,0xff,
		0x0c,0x2c,0x0f,0xbf,0xbd,0x1d,0x5c,0x40,0xfe,0x7e,0x69,0xa5,0x25,0xad,0x53,0xbd};

#else  //self  pubkey
    unsigned char mod_N[256] =
		{0xd3,0x09,0x95,0xb6,0x3d,0x78,0x72,0x7e,0x58,0x51,0x6d,0xc6,0xdb,0x95,0x98,0x16,
		0xb1,0x84,0x75,0xf4,0xf6,0x6c,0xc3,0x94,0x6c,0x33,0xf0,0xa7,0xaf,0x0c,0x5a,0x1b,
		0xb4,0x69,0xd3,0x0e,0x04,0xb5,0x42,0xc7,0xb2,0xb3,0x3f,0x26,0x3b,0x4f,0xe4,0xbb};
#endif

    if (NULL == encrypt_data) {
        debugf("input encrypt_data NULL \r\n");
	ret = -1;
        return ret;
    }

    memset(revice_raw_data, 0x0, sizeof(revice_raw_data));
    length = RSA_Verify(pub_E, mod_N, 2048, encrypt_data, revice_raw_data);
    if (0 > length) {
        debugf("rsa verify dec failed err:%d\n", length);
        ret = -1;
        return ret;
    }

    dumpHex("revice_raw_data", revice_raw_data, sizeof(revice_raw_data));

    memcpy(imeiNo, revice_raw_data, XX_IMEI_LEN);
    debugf("Verify return imeiNo: %s \r\n",imeiNo);

    ret = 0;
    return ret;
}

char *get_product_imei1(void)
{
    int ret = -1;
    char temp_buf[16]={0};

#if TEST_IMEI_DATA //test imei_buf
    ret = fb_verify_imei(test_imei_buf, temp_buf);
    memcpy(g_imei1_number, temp_buf, sizeof(g_imei1_number));
    return g_imei1_number;
#else
    const char *type = "IMEI1";
    unsigned char value_buf[XX_IMEI1_LEN] = {0};

    memset(value_buf, 0x0, sizeof(value_buf));
    ret = read_protect_data_ex(type, value_buf, XX_IMEI1_LEN);
    if (!ret) {
        ret = fb_verify_imei(value_buf, temp_buf);
	memset(g_imei1_number, 0x0, sizeof(g_imei1_number));
	if (0 != ret) return NULL;
	memcpy(g_imei1_number, temp_buf, sizeof(g_imei1_number));
	debugf("[g_imei1_number]--- %s \r\n", g_imei1_number);
	return g_imei1_number;
    }
#endif

    return NULL;
}

char *get_product_imei2(void)
{
    int ret = -1;
    char temp_buf[16]={0};

#if TEST_IMEI_DATA //test imei_buf
    ret = fb_verify_imei(test_imei_buf, temp_buf);
    memcpy(g_imei2_number, temp_buf, sizeof(g_imei2_number));
    return g_imei2_number;
#else
    const char *type = "IMEI2";
    unsigned char value_buf[XX_IMEI2_LEN] = {0};

    memset(value_buf, 0x0, sizeof(value_buf));
    ret = read_protect_data_ex(type, value_buf, XX_IMEI2_LEN);
    if (!ret) {
        ret = fb_verify_imei(value_buf, temp_buf);
	memset(g_imei2_number, 0x0, sizeof(g_imei2_number));
	if (0 != ret) return NULL;
	memcpy(g_imei2_number, temp_buf, sizeof(g_imei2_number));
	debugf("[g_imei2_number]--- %s \r\n",g_imei2_number);
        return g_imei2_number;
    }
#endif

    return NULL;
}
#endif

#ifdef CONFIG_HMD_FASTBOOT
/*modif to support the sp15 64 bit sn NO */
char *get_product_sn()
{
	SP09_PHASE_CHECK_T phase_check_sp09;
	SP15_PHASE_CHECK_T phase_check_sp15;
	uint32_t magic;

	memset(serial_number_to_transfer, 0x0, SP15_MAX_SN_LEN);
	strcpy(serial_number_to_transfer, "0000000000000000");
	if (0 != common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(magic), (uint64_t)MISCDATA_PHONE_SN_BASE, (char *)&magic)) {
		errorf("read miscdata error.\n");
		return serial_number_to_transfer;
	}
	debugf("get_product_sn start 2  magic=%x\n",magic);
	debugf("get_product_sn start 2.5  size of SP09=%d,SP15=%d   \n",sizeof(SP09_PHASE_CHECK_T),sizeof(SP15_PHASE_CHECK_T));
	
	if(magic == SP09_SPPH_MAGIC_NUMBER){
		if(common_raw_read(PRODUCTINFO_FILE_PATITION,sizeof(phase_check_sp09), (uint64_t)MISCDATA_PHONE_SN_BASE, (char *)&phase_check_sp09)){
			debugf("sp09 read miscdata error.\n");
			return serial_number_to_transfer;
		}
		if(strlen(phase_check_sp09.SN1)){
			memcpy(serial_number_to_transfer, phase_check_sp09.SN1, SP09_MAX_SN_LEN);
		}
	}else if(magic == SP15_SPPH_MAGIC_NUMBER){	
		if(common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp15), (uint64_t)MISCDATA_PHONE_SN_BASE ,(char *)&phase_check_sp15)){
			debugf("sp15 read miscdata error.\n");
			return serial_number_to_transfer;
		}
		if(strlen(phase_check_sp15.SN1)){
			memcpy(serial_number_to_transfer, phase_check_sp15.SN1, SP15_MAX_SN_LEN);
		}
	}
	debugf("get_product_sn start 3  serial_number_to_transfer=%s\n",serial_number_to_transfer);
	return serial_number_to_transfer;
}
void get_product_sn_temp(char *psn){
	debugf("get_product_sn_temp 1  serial_number_to_transfer=%s\n",serial_number_to_transfer);
	serial_number_to_transfer[SP15_MAX_SN_LEN]='\0';
	debugf("get_product_sn_temp 1.1  serial_number_to_transfer=%s\n",serial_number_to_transfer);
	strcpy(psn, serial_number_to_transfer);
//	psn=serial_number_to_transfer;
	debugf("get_product_sn_temp 1  psn=%s\n",psn);
}

int set_product_sn(char *psn, int len)
{
	static const char *serialno_def = "0000000000000000";
	SP09_PHASE_CHECK_T phase_check_sp09;
	SP15_PHASE_CHECK_T phase_check_sp15;
	uint32_t magic;
	debugf("set_product_sn 1  psn=%s\n",psn);
	if (len < 0 || (len && !psn))
		return -1;

	if (0 != common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(magic),
			(uint64_t)MISCDATA_PHONE_SN_BASE, (char *)&magic)) {		
		errorf("read miscdata error.\n");
		return -1;
	}
	debugf("set_product_sn 1  magic=%x\n",magic);
	if (magic == SP09_SPPH_MAGIC_NUMBER) {
		if (common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp09),
				(uint64_t)MISCDATA_PHONE_SN_BASE, (char *)&phase_check_sp09)) {			
			errorf("sp09 read miscdata error.\n");
			return -1;
		}

		if (len > sizeof(phase_check_sp09.SN1)) {
			errorf("set length(%d) is larger than sp09 limit.\n", len);
			return -1;
		}

		memset(phase_check_sp09.SN1, 0, sizeof(phase_check_sp09.SN1));
		if (!len)
			memcpy(phase_check_sp09.SN1, serialno_def, strlen(serialno_def));
		else
			memcpy(phase_check_sp09.SN1, psn, len);

debugf("set_product_sn 3  phase_check_sp09.SN1=%s\n",phase_check_sp09.SN1);
		if (common_raw_write(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp09),
				(uint64_t)0, (uint64_t)MISCDATA_PHONE_SN_BASE, (char *)&phase_check_sp09)) {			
			errorf("sp09 write miscdata error.\n");
			return -1;
		}

		return 0;
	} else if(magic == SP15_SPPH_MAGIC_NUMBER) {
		if (common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp15),
				(uint64_t)MISCDATA_PHONE_SN_BASE ,(char *)&phase_check_sp15)) {			
			errorf("sp15 read miscdata error.\n");
			return -1;
		}

		if (len > sizeof(phase_check_sp15.SN1)) {
			errorf("set length(%d) is larger than sp15 limit.\n", len);
			return -1;
		}

		memset(phase_check_sp15.SN1, 0, sizeof(phase_check_sp15.SN1));
		if (!len)
			memcpy(phase_check_sp15.SN1, serialno_def, strlen(serialno_def));
		else
			memcpy(phase_check_sp15.SN1, psn, len);
		if (common_raw_write(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp15),
				(uint64_t)0, (uint64_t)MISCDATA_PHONE_SN_BASE, (char *)&phase_check_sp15)) {	
			errorf("sp15 write miscdata error.\n");
			return -1;
		}

		return 0;
	} else {
		errorf("unsupport magic %x.\n", magic);
	}

	return -1;
}
#else
/*modif to support the sp15 64 bit sn NO */
char *get_product_sn(void)
{
	SP09_PHASE_CHECK_T phase_check_sp09;
	SP15_PHASE_CHECK_T phase_check_sp15;
	uint32_t magic;

	memset(serial_number_to_transfer, 0x0, SP15_MAX_SN_LEN);

	strcpy(serial_number_to_transfer, "0123456789ABCDEF");
	if (0 != common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(magic), (uint64_t)0, (char *)&magic)) {
		errorf("read miscdata error.\n");
		return serial_number_to_transfer;
	}
	if(magic == SP09_SPPH_MAGIC_NUMBER){
		if(common_raw_read(PRODUCTINFO_FILE_PATITION,sizeof(phase_check_sp09), (uint64_t)0, (char *)&phase_check_sp09)){
			debugf("sp09 read miscdata error.\n");
			return serial_number_to_transfer;
		}
		if(strlen(phase_check_sp09.SN1)){
			memcpy(serial_number_to_transfer, phase_check_sp09.SN1, SP09_MAX_SN_LEN);
		}
	}else if(magic == SP15_SPPH_MAGIC_NUMBER){
		if(common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp15), (uint64_t)0 ,(char *)&phase_check_sp15)){
			debugf("sp15 read miscdata error.\n");
			return serial_number_to_transfer;
		}
		if(strlen(phase_check_sp15.SN1)){
			memcpy(serial_number_to_transfer, phase_check_sp15.SN1, SP15_MAX_SN_LEN);
		}
	}
	return serial_number_to_transfer;
}

#ifdef CONFIG_FASTBOOT_SECURITY_DOWNLOAD
int set_product_sn(char *psn, int len)
{
	static const char *serialno_def = "0123456789ABCDEF";
	SP09_PHASE_CHECK_T phase_check_sp09;
	SP15_PHASE_CHECK_T phase_check_sp15;
	uint32_t magic;

	if (len < 0 || (len && !psn))
		return -1;

	if (0 != common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(magic),
			(uint64_t)0, (char *)&magic)) {
		errorf("read miscdata error.\n");
		return -1;
	}

	if (magic == SP09_SPPH_MAGIC_NUMBER) {
		if (common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp09),
				(uint64_t)0, (char *)&phase_check_sp09)) {
			errorf("sp09 read miscdata error.\n");
			return -1;
		}

		if (len > sizeof(phase_check_sp09.SN1)) {
			errorf("set length(%d) is larger than sp09 limit.\n", len);
			return -1;
		}

		memset(phase_check_sp09.SN1, 0, sizeof(phase_check_sp09.SN1));
		if (!len)
			memcpy(phase_check_sp09.SN1, serialno_def, strlen(serialno_def));
		else
			memcpy(phase_check_sp09.SN1, psn, len);

		if (common_raw_write(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp09),
				(uint64_t)0, (uint64_t)0, (char *)&phase_check_sp09)) {
			errorf("sp09 write miscdata error.\n");
			return -1;
		}

		return 0;
	} else if(magic == SP15_SPPH_MAGIC_NUMBER) {
		if (common_raw_read(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp15),
				(uint64_t)0 ,(char *)&phase_check_sp15)) {
			errorf("sp15 read miscdata error.\n");
			return -1;
		}

		if (len > sizeof(phase_check_sp15.SN1)) {
			errorf("set length(%d) is larger than sp15 limit.\n", len);
			return -1;
		}

		memset(phase_check_sp15.SN1, 0, sizeof(phase_check_sp15.SN1));
		if (!len)
			memcpy(phase_check_sp15.SN1, serialno_def, strlen(serialno_def));
		else
			memcpy(phase_check_sp15.SN1, psn, len);

		if (common_raw_write(PRODUCTINFO_FILE_PATITION, sizeof(phase_check_sp15),
				(uint64_t)0, (uint64_t)0, (char *)&phase_check_sp15)) {
			errorf("sp15 write miscdata error.\n");
			return -1;
		}

		return 0;
	} else {
		errorf("unsupport magic %x.\n", magic);
	}

	return -1;
}
#endif
#endif

void fdt_fixup_all(u8 *fdt_blob)
{
	uint32_t fdt_size;
	boot_img_hdr *hdr = raw_header;
	int err;
	char  *boot_mode_type_str;

	if (fdt_check_header(fdt_blob) != 0) {
		errorf("image is not a fdt\n");
	}

#ifdef CONFIG_SPLASH_SCREEN
	fdt_fixup_lcdid(fdt_blob);
	fdt_fixup_lcdname(fdt_blob);
	fdt_fixup_lcdbase(fdt_blob);
	fdt_fixup_lcdsize(fdt_blob);

	fdt_fixup_lcdbpix(fdt_blob);
#endif

	//fdt_fixup_dram_training(fdt_blob);
	fdt_fixup_ddr_size(fdt_blob);
	fdt_fixup_ro_boot_ramsize(fdt_blob);
	fdt_fixup_ddrsize_range(fdt_blob);
	fdt_fixup_hwfeature(fdt_blob);
	fdt_fixup_cpuinfo_hwfeature(fdt_blob);
	fdt_fixup_soc_module(fdt_blob);
	fdt_fixup_sysdump_uboot(fdt_blob);
	fdt_fixup_sysdump_magic(fdt_blob);
#ifdef CONFIG_SECURE_BOOT
	fdt_fixup_secureboot_param(fdt_blob);
#endif
	fdt_fixup_wdten(fdt_blob);
	fdt_fixup_dswdten(fdt_blob);
#ifdef CONFIG_NAND_BOOT
	fdt_fixup_mtd(fdt_blob);
#ifdef CONFIG_UBI_ATTACH_MTD
	fdt_fixup_ubi_ai(fdt_blob);
#endif
#endif
#ifdef CONFIG_MEM_LAYOUT_DECOUPLING
	char *modem_part = DECOUPLING_INFO_PARTITION;
#ifdef CONFIG_ANDROID_AB
	char temp[128];
	char *ab_slot = getenv("slot");
	if (ab_slot) {
		snprintf(temp, ARRAY_SIZE(temp), "%s%s", DECOUPLING_INFO_PARTITION, ab_slot);
		modem_part = temp;
	}
#endif
	fdt_fixup_cp_coupling_info(fdt_blob, modem_part);
#ifdef CONFIG_SUPPORT_NR
	fdt_fixup_cp_coupling_info(fdt_blob, DECOUPLING_INFO_PARTITION_NRPHY);
	fdt_fixup_cp_coupling_info(fdt_blob, DECOUPLING_INFO_PARTITION_V3PHY);
	fdt_fixup_cp_coupling_info(fdt_blob, DECOUPLING_INFO_PARTITION_PHY);
#endif
#endif

#if defined (CONFIG_SP_DDR_BOOT) && defined (CONFIG_MEM_LAYOUT_DECOUPLING)
	/* sp ddr boot info */
	g_res_spbootcode_info = fdt_fixup_sp_info(fdt_blob);
#endif

	/*max let cp_cmdline_fixup befor fdt_fixup_cp_boot*/
	cp_cmdline_fixup();
	fdt_fixup_cp_boot(fdt_blob);

	boot_mode_type_str = getenv("bootmode");
	if (NULL != boot_mode_type_str)
	{
		if(!strncmp(boot_mode_type_str, "sprdisk", 7)) {
			fdt_fixup_memleakon(fdt_blob);
		}
	}

	/*for verified boot*/
	fdt_fixup_verified_boot(fdt_blob);
	fdt_fixup_flash_lock_state(fdt_blob);
	fdt_fixup_serialno(fdt_blob);

#ifdef CONFIG_FASTBOOT_SECURITY_DOWNLOAD
	fdt_fixup_oem_repair(fdt_blob);
#endif
	fdt_fixup_chosen_bootargs_board_private(fdt_blob);

#ifdef CONFIG_SANSA_SECBOOT
	//fdt_fixup_socid(fdt_blob);
#endif

	/* for non iq mode, remove reserved iq memory from dtb */
	fdt_fixup_iq_reserved_mem(fdt_blob);

#ifdef CONFIG_BOARD_KERNEL_CMDLINE
	/* board kernel cmdline in header of boot.img */
	fdt_fixup_board_kernel_cmdline(fdt_blob);
	/* board kernel cmdline in header of vendorboot.img */
	fdt_fixup_board_kernel_cmdline_from_vendorboot(fdt_blob);
#endif
#ifdef CONFIG_UDC
	fdt_fixup_udc_cmdline(fdt_blob);
#endif
	//add for hmd data
#ifdef CONFIG_HMD_ONE_IMAGE
	fdt_fixup_hmd_cmdline(fdt_blob);
#endif
	fdt_fixup_dtbo_index(fdt_blob);
	/* if enabled, set loglevel = 7*/
	fdt_fixup_loglevel(fdt_blob);
	fdt_fixup_system_mount_part_num(fdt_blob);

	fdt_fixup_switch_storage_probe(fdt_blob);

#if (defined(CONFIG_GET_CPU_SERIAL_NUMBER) || defined(CONFIG_GET_CPU_SERIAL_NUMBER_NO_WD))
	fdt_fixup_cpu_serial_number(fdt_blob);
#endif

#ifdef DEBUG
	fdt_fixup_selinux_switch(fdt_blob);
#endif

#ifdef CONFIG_VBOOT_V2
    fdt_fixup_vboot(fdt_blob);
#endif

#ifdef CONFIG_ANDROID_AB
	fdt_fixup_add_slot_suffix(fdt_blob);
	fdt_fixup_add_force_mode(fdt_blob);
#endif

#if defined(CONFIG_UFS) && defined(CONFIG_MMC)
	fdt_fixup_boot_device(fdt_blob);
#endif

	fdt_fixup_first_mode(fdt_blob);
	fdt_fixup_bootcause(fdt_blob);
	fdt_fixup_pwroffcause(fdt_blob);
	fdt_fixup_charger_parameters(fdt_blob);
	fdt_fixup_battery_id_parameters(fdt_blob);
#ifdef CONFIG_EMMC_WP
	if(g_part_protected==1)
	{
	fdt_fixup_protect_part(fdt_blob);
	}
#endif
#ifdef DISABLE_UART
	extern int con_en;
	if(!con_en)
		fdt_close_console(fdt_blob);
#endif

#ifdef CONFIG_SENSOR_HUB_UBOOT
	fdt_fixup_sensor_name(fdt_blob);
#endif

	if(reboot_mode_check() != CMD_TOS_PANIC_MODE)
		fdt_fixup_tee_reserved_mem(fdt_blob);

	fdt_fixup_uboot_log_reserved(fdt_blob);

	fdt_fixup_startup_core(fdt_blob);

	fdt_fixup_vendor_init_flag(fdt_blob);

#ifdef CONFIG_CREATE_KASLR_SEED
	fdt_fixup_kaslr_seed(fdt_blob);
#endif
	return;
}

void fdt_fixup_all_x86(u8 *fdt_blob)
{
	uint32_t fdt_size;
	boot_img_hdr *hdr = raw_header;
	int err;
	char  *boot_mode_type_str;

	if (fdt_check_header(fdt_blob) != 0) {
		errorf("image is not a fdt\n");
	}

#ifdef CONFIG_SPLASH_SCREEN
	fdt_fixup_lcdid(fdt_blob);
	fdt_fixup_lcdname(fdt_blob);
	fdt_fixup_lcdbase(fdt_blob);
	fdt_fixup_lcdsize(fdt_blob);

	fdt_fixup_lcdbpix(fdt_blob);
#endif

	fdt_fixup_serialno(fdt_blob);

#ifdef CONFIG_MEM_LAYOUT_DECOUPLING
	fdt_fixup_cp_coupling_info(fdt_blob, DECOUPLING_INFO_PARTITION);
#ifdef CONFIG_SUPPORT_NR
	fdt_fixup_cp_coupling_info(fdt_blob, DECOUPLING_INFO_PARTITION_NRPHY);
	fdt_fixup_cp_coupling_info(fdt_blob, DECOUPLING_INFO_PARTITION_V3PHY);
	fdt_fixup_cp_coupling_info(fdt_blob, DECOUPLING_INFO_PARTITION_PHY);
#endif
#endif

	/*max let cp_cmdline_fixup befor fdt_fixup_cp_boot*/
	cp_cmdline_fixup();

	fdt_fixup_cp_boot(fdt_blob);

	/*for verified boot*/
	fdt_fixup_verified_boot(fdt_blob);
	fdt_fixup_flash_lock_state(fdt_blob);

	/* for non iq mode, remove reserved iq memory from dtb */
	fdt_fixup_iq_reserved_mem(fdt_blob);

	fdt_fixup_pmic_wa(fdt_blob);

#ifdef CONFIG_BOARD_KERNEL_CMDLINE
	/* board kernel cmdline in header of boot.img */
	fdt_fixup_board_kernel_cmdline(fdt_blob);
	/* board kernel cmdline in header of vendorboot.img */
	fdt_fixup_board_kernel_cmdline_from_vendorboot(fdt_blob);
#endif

	/* if enabled, set loglevel = 7*/
	fdt_fixup_loglevel(fdt_blob);
	fdt_fixup_system_mount_part_num(fdt_blob);

#ifdef CONFIG_VBOOT_V2
    fdt_fixup_vboot(fdt_blob);
#endif
}

#ifdef CONFIG_X86
static int start_linux_x86()
{
	struct boot_params *base_ptr;
	struct boot_img_hdr *boot_hdr = (void *)raw_header;
	uint64_t load_address = 0;
	char *bzImage_addr = KERNEL_ADR;
	ulong bzImage_size = 0;
	ulong initrd_addr = RAMDISK_ADR;
	ulong initrd_size = PAD_SIZE(boot_hdr->ramdisk_size, KERNL_PAGE_SIZE);
	int image_64bit = 0;

	debugf("initrd_size: 0x%lx\n", initrd_size);
	disable_interrupts();
	wbinvd();

#ifndef CONFIG_ZEBU
	/*start modem CP */
	modem_entry();
#endif

	/* Setup board for maximum PC/AT Compatibility */
	setup_pcat_compatibility();
	/* Lets look for */
	base_ptr = load_zimage(bzImage_addr, bzImage_size, &load_address);

	if (!base_ptr) {
		puts("## Kernel loading failed ...\n");
		return -1;
	}
	if (setup_zimage(base_ptr, (char *)base_ptr + COMMAND_LINE_OFFSET,
			0, initrd_addr, initrd_size)) {
		puts("Setting up boot parameters failed ...\n");
		return -1;
	}
	image_64bit = image_check64(base_ptr);
	/* we assume that the kernel is in place */
	return boot_linux_kernel((ulong)base_ptr, load_address, image_64bit);
}
#endif

#ifdef CONFIG_ARM
static int start_linux(uchar *dt_addr)
{
#ifdef CONFIG_OF_LIBFDT
	void (*theKernel) (int zero, int arch, u32 params);
	theKernel = (void (*)(void *, int, int, int))KERNEL_ADR;

	/*disable all caches */
	cleanup_before_linux();

	/*start modem CP */
#ifndef CONFIG_ZEBU
	modem_entry();
#endif

#ifdef CONFIG_MINI_TRUSTZONE
	trustzone_entry(TRUSTZONE_ADR + 0x200);
#endif

#ifdef CONFIG_TIME_STATISTIC
	tuboot_e = SCI_GetTickCount();
	/* append to bootargs */
	if (fdt_fixup_timeconsuming(dt_addr)) {
		errorf("failed to append timeconsuming to bootargs\n");
	}
#endif

	/* jump to kernel with register set */
	theKernel(0, machine_arch_type, (u32)dt_addr);
#else
	void (*theKernel) (int zero, int arch, u32 params);
	u32 machine_type = 0;

	machine_type = machine_arch_type;	/* get machine type */
	theKernel = (void (*)(int, int, u32))KERNEL_ADR;	/* set the kernel address */

	/*start modem CP */
	cp_cmdline_fixup();

	/*disable all caches */
	cleanup_before_linux();

	/*start modem CP */
	modem_entry();

#ifdef CONFIG_TIME_STATISTIC
	tuboot_e = SCI_GetTickCount();
	/* append to bootargs */
	if (fdt_fixup_timeconsuming(dt_addr)) {
		errorf("failed to append timeconsuming to bootargs\n");
	}
#endif

	/* jump to kernel with register set */
	theKernel(0, machine_type, VLX_TAG_ADDR);
#endif /*CONFIG_OF_LIBFDT */
	while (1) ;
	return 0;
}
#endif
static int start_linux_armv8(uchar *dt_addr)
{
	void (*theKernel) (void *dtb_addr, int zero, int arch, int reserved);
	theKernel = (void (*)(void *, int, int, int))KERNEL_ADR;

	/*before switch to el2,flush all cache */
	/*FIXME: cleanup_before_linux() will cause panic here, we need to find the solution*/
	flush_dcache_range(CONFIG_SYS_SDRAM_BASE, CONFIG_SYS_SDRAM_END);
#ifdef CONFIG_DUAL_DDR
	flush_dcache_range(CONFIG_SYS_SDRAM_BASE2, CONFIG_SYS_SDRAM_END2);
#endif

	/*sharkle and sharklj1 need disable mmu and cache before jump into kernel*/
	cleanup_before_linux();

#ifndef CONFIG_ZEBU
	/*start modem CP */
	modem_entry();
#endif

#ifdef CONFIG_MINI_TRUSTZONE
	trustzone_entry(TRUSTZONE_ADR + 0x200);
#endif

#ifdef CONFIG_TIME_STATISTIC
	tuboot_e = SCI_GetTickCount();
	/* append to bootargs */
	if (fdt_fixup_timeconsuming(dt_addr)) {
		errorf("failed to append timeconsuming to bootargs\n");
	}
#endif

	/*kernel must run in el2, so here switch to el2 */
	armv8_switch_to_el2();
	theKernel(dt_addr, 0, 0, 0);

	/*never enter here*/
	while (1) ;
	return 0;
}

extern uint32_t uboot_start_time;
extern int read_mux_cfg_flag(void);

void vlx_entry(uchar *dt_addr)
{
#ifdef CONFIG_FASTBOOT_SECURITY_DOWNLOAD
	/* clear reboot-edl flag if necessary */
	if (!fb_check_reboot_edl(NULL)) {
		(void)fb_require_reboot_edl(0);
	}
#endif

	char *bootmode = getenv("bootmode");
	uint32_t consume_time;

	consume_time = SCI_GetTickCount() - uboot_start_time;
	printf("enter mode %s, consume time: %dms, boot_reason: %s,pwroff_reason: %s\n",
		!bootmode ? "normal" : bootmode, consume_time,
		!bootcause_cmdline ? "Bootcause hasn't been set yet" : bootcause_cmdline,
		!pwroffcause_cmdline ? "pwroffcause hasn't been set yet" : pwroffcause_cmdline);

#ifdef ZCFG_KEY_VOLUME_DOWN_USE_EXTINT
    __raw_writel(0x10, CTL_PIN_BASE + 0x208);
#endif

	/* the last time to write log */
	write_log_last();

#ifdef DFS_ON_ARM7
	cp_dfs_param_for_arm7();
#endif

	/*shutdown usb ldo, can't shutdown it in the ldo_sleep.c because download mode must use usb */
	/*if USB opens Pin mux config in chipram, can't shutdown usb ldo */

#ifdef CONFIG_USBPINMUX
	if (!read_mux_cfg_flag()) {
		usb_driver_exit();
		printf("usb_pin_mux config is closed!\n");
	}
#else
	usb_driver_exit();
#endif

#ifdef CONFIG_ARM64
	smp_kick_all_cpus();
	start_linux_armv8(dt_addr);
#endif
#ifdef CONFIG_ARM
	start_linux(dt_addr);
#endif
#ifdef CONFIG_X86
	start_linux_x86();
#endif
}
