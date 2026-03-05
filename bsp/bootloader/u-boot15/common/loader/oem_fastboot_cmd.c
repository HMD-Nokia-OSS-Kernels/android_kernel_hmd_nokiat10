#include "oem_fastboot_cmd.h"
#include <common.h>
#include <malloc.h>
#include <android_bootimg.h>
#include <boot_mode.h>
#include <dl_common.h>
#include "sparse_format.h"
#include <linux/usb/usb_uboot.h>
#include <sprd_common_rw.h>
#include <secureboot/sec_common.h>
#include "miscdata_def.h"
#include "protect_data_def.h"
#include "sprd_cpcmdline.h"

#ifdef CONFIG_HMD_FASTBOOT

typedef void (*fastboot_cmd_fn)(const char *, void *, unsigned);
struct fastboot_cmd_desc {
	char * name;
	fastboot_cmd_fn cb;
};

#define EXPAND(NAME) #NAME
#define TARGET(NAME) EXPAND(NAME)


#define MAX_RSP_SIZE            128

extern int POWP_flag;
extern int hardware_level;
extern unsigned char auth_data[AUTH_DATA_LEN+1];
extern void fb_cmd_oem_permission(const char *arg, void *data, uint64_t sz);
extern int rsa_encrypt_data(unsigned char *send_data);
extern void fastboot_enter_cali_mode(u8 cail_mode, u8 cail_freq);
extern int sprd_get_imgversion(int imgType, unsigned int* swVersion);
extern int get_lcs(uint32_t *p_lcs);
extern int get_lock_status(void);
enum rsa_encrypt_mode{
	RSA_ENCRYPT_HMD = 0,
	RSA_ENCRYPT_FACTORY,
	RSA_ENCRYPT_ALL,
};
extern char *get_product_imei1(void);
extern char *get_product_imei2(void);

int rsa_encrypt_data_flag = RSA_ENCRYPT_HMD;

extern char upload_buf[UPLOADE_SIZE];
extern unsigned int upload_len;

#if  1//def REFERENCE/*REF*/
	char sw_pub_key[SW_PUB_KEY_LEN+1] =
"MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAy2uoaZIaicZNe4JSEtA8\
4yrTIuuXiqrOrtVNCghYz6AXqc4GBHYCcVfWQN4ti8VYCA/M6fxlhjm5JkKMxj4W\
nya8iOKG9rvdzIsLQSWltMIcfjG/Fnsjx0SMkBhZmsRY/0RN5zeWMkRJ+FW/7z0M\
TD31qEeI7lHP78vVEgEyoc/pRZPmdD0nM9htd28arRwm6c4vEatiqpDLPu0abIGT\
oIXKeHLLSpJx+Ykb7RDZCQVjS27WFl83jZbvjFj1ES9xDb0ijSpihiDffpiZPXxE\
8Wa9GHVTHKYLLM46GXgbtvElm/jadq0As5x92ODysHRUys23HZl83n3mmtedLR5f\
aQIDAQAB";
#else ifdef REFERENCE_PLUS/*REP*/
	char sw_pub_key[SW_PUB_KEY_LEN+1] =
"MIIBIjANBgkqhkiG9w0BAQEAABBSOCAQ8AMIIBgKCAQEAyBNeW2UiDLDMIhLv6vw1\
L+JVP6oo3vmOPwFVO/KtU9IgjZE7FLP36GtD3Amhn8bx5FY7UiQUgZMBjUx9hv9S\
sYVQIWbxxZNclWQ9uT+G2SmVnIvkdHPNoasg2153WyFUpEt7t0tvF+KrTfplAJQ7\
+6+EFzQHQsnkbBc0MM2h4OqxD/B8H8tpbowSNhX5wkhnQ5RDk30oM7OFDjeZuxgQ\
hDd0wripM7bmmCzJ/thRbBwO1g9TMH/ias265vppubMmx/xKOsb5BEj+POI3lZlG\
iWEaMwQZl/UNQteIBNk3/d26y3J2yIVBemOtMujblmAasGwbTRRtcJzV767AuUMO\
mwIDAQAB";
#endif

struct mode_key_table {
	char *mode;
	unsigned char *key;
	int key_len;
	int mode_flag;
};

int fastboot_mode_flag = MODE_FASTBOOT_BASIC;
char text_verify[48];
extern char sn_buf[];
int mode_flag = 0;


char * strtok_r(char *s, const char *delim, char **last)
{
    char *spanp;
    int c, sc;
    char *tok;
    if (s == NULL && (s = *last) == NULL)
        return (NULL);
        /*
        * Skip (span) leading delimiters (s += strspn(s, delim), sort of).
        */
cont:
    c = *s++;
    for (spanp = (char *)delim; (sc = *spanp++) != 0;) {
        if (c == sc)
            goto cont;
    }
    if (c == 0) { /* no non-delimiter characters */
        *last = NULL;
        return (NULL);
    }
    tok = s - 1;
    /*
    * Scan token (scan for delimiters: s += strcspn(s, delim), sort of).
    * Note that delim must have one NUL; we stop if we see that, too.
    */
    for (;;) {
        c = *s++;
        spanp = (char *)delim;
        do {
            if ((sc = *spanp++) == c) {
                if (c == 0)
                    s = NULL;
                else
                   s[-1] = 0;
                *last = s;
                return (tok);
             }
        } while (sc != 0);
    }
}

void cmd_oem_getsecurityversion(const char *arg, void *data, unsigned size) {
        //now it is 101-version for adapting HMD flash tool
        xx_fastboot_info("112");
        fastboot_okay("");
}

void cmd_oem_getdllname(const char *arg, void *data, unsigned size) {
	/*the value of return refer to our tool lib*/
    xx_fastboot_info("dllname=HmdLibrary_wtwd:oem enter_calibration");
	fastboot_okay("");
}

void cmd_oem_auth_start(const char *arg, void *data, unsigned size) {
	int ret = -1;

	rsa_encrypt_data_flag = RSA_ENCRYPT_HMD;

	memset(upload_buf,0,sizeof(upload_buf));
	ret = rsa_encrypt_data(upload_buf);
	if(ret == 0){
		upload_len = AUTH_DATA_LEN;
		fastboot_okay("");
	}else
		fastboot_fail("rsa encrypt failed");

	return;
}

void cmd_oem_factory_auth_start(const char *arg, void *data, unsigned size) {

	int ret = -1;

	rsa_encrypt_data_flag = RSA_ENCRYPT_FACTORY;

	memset(upload_buf,0,sizeof(upload_buf));
	ret = rsa_encrypt_data(upload_buf);
	if(ret == 0){
		upload_len = AUTH_DATA_LEN;
		char info[60] = "";
		int str_len;
		int i=0;
		for(i=0;i<7;i++){
			memset(info, 0x0,sizeof(info));
			memcpy(info, upload_buf+(i*50)*sizeof(char), 50*sizeof(char));			
			str_len = strlen(info);
			info[str_len] = '\0';
			xx_fastboot_info(info);
		}

		fastboot_okay("");
	}
	else
		fastboot_fail("factory rsa encrypt failed");

	return;
}

void cmd_oem_enter_calibration(const char *arg, void *data, unsigned size)
{
	/*calibration default para is: 1,0,146*/
	unsigned char cail_mode = 1;
	unsigned char cail_freq = 0;
	char *tok;
	const char *delim = " ";

	tok = strtok(NULL, delim);
	if (tok) {
		cail_mode = (unsigned char)simple_strtoul(tok, NULL, 10);
	}

	tok = strtok(NULL, delim);
	if (tok) {
		cail_freq = (unsigned char)simple_strtoul(tok, NULL, 10);
	}

	debugf("cail_mode=%d, cail_freq=%d\n", cail_mode, cail_freq);

	fastboot_enter_cali_mode(cail_mode, cail_freq);

	fastboot_okay("");
	mdelay(5000);//add for PGN-1704 Failed to write SN\IMEI\WIFI\BT\SIMLOCK using DeviceKit
	lcd_clear();
	lcd_splash("logo");

	calibration_mode();
}

void cmd_oem_get_devinfo(const char *arg, void *data, uint64_t sz)
{
	int ret, status;
	char tempword[20] = "empty";
	//int temp_int=1;
	char info[256] = "";
	int str_len;
	char tembuf[128] = {0};
	char skuid[128] = {0};
	char tacode[128] = {0};
	char simslot_buf[16] = {0};
	unsigned int simslot_buf_len=0;
	int hardware_level = 1;//sprd_get_hardwareid_info();

	xx_fastboot_info("");
	xx_fastboot_info("{");

	memset(info, 0x0,sizeof(info));
	memset(skuid, 0x0,sizeof(skuid));

	ret = common_raw_read("miscdata", (uint64_t )MISCDATA_SKU_ID_DATA_LEN, (uint64_t)MISCDATA_SKU_ID_BASE, skuid);
	

	if(0 != ret)
		debugf("%s:%d common raw read return%d\r\n",__func__, __LINE__, ret);
	sprintf(info, "\"SKUID\"\: \"%s\",", skuid);
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"Project\"\: \"%s\",", XX_PROJECT_NAME);
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	

	memset(tacode, 0x0,sizeof(tacode));
	ret = common_raw_read("miscdata", (uint64_t )MISCDATA_TA_CODE_DATA_LEN, (uint64_t)MISCDATA_TA_CODE_BASE, tacode);

	if(0 != ret)
		debugf("%s:%d common raw read return%d\r\n",__func__, __LINE__, ret);
		
		
	memset(info, 0x0,sizeof(info));
	//TODO
	if(!strcmp(skuid, "600WW") && !strcmp(tacode, "TA-1457")){
		sprintf(info, "\"Product\"\: \"%s\",", "Penguin_00WW");
	}else if(!strcmp(skuid, "600EEA") && !strcmp(tacode, "TA-1457")){
		sprintf(info, "\"Product\"\: \"%s\",", "Penguin_00EEA");
	}else if(!strcmp(skuid, "600RU") && !strcmp(tacode, "TA-1457")){
		sprintf(info, "\"Product\"\: \"%s\",", "Penguin_00RU");
	}else if(!strcmp(skuid, "600CLA") && !strcmp(tacode, "TA-1462")){
		sprintf(info, "\"Product\"\: \"%s\",", "PenguinWifi_00WW");
	}else if(!strcmp(skuid, "600TEL") && !strcmp(tacode, "TA-1462")){
		sprintf(info, "\"Product\"\: \"%s\",", "PenguinWifi_00WW");
	}else if(!strcmp(skuid, "600ID") && !strcmp(tacode, "TA-1472")){
		sprintf(info, "\"Product\"\: \"%s\",", "Penguin_00ID");
	}else if(!strcmp(skuid, "600WW") && !strcmp(tacode, "TA-1472")){
		sprintf(info, "\"Product\"\: \"%s\",", "PenguinWifi_00WW");
	}else if(!strcmp(skuid, "600RU") && !strcmp(tacode, "TA-1472")){
		sprintf(info, "\"Product\"\: \"%s\",", "PenguinWifi_00RU");
	}else if(!strcmp(skuid, "600EEA") && !strcmp(tacode, "TA-1472")){
		sprintf(info, "\"Product\"\: \"%s\",", "PenguinWifi_00EEA");
	}else if(!strcmp(skuid, "600WV") && !strcmp(tacode, "TA-1503")){
		sprintf(info, "\"Product\"\: \"%s\",", "Penguin_00WV");
	}else if(!strcmp(skuid, "600WV") && !strcmp(tacode, "TA-1512")){
		sprintf(info, "\"Product\"\: \"%s\",", "Penguin_00WV");
	}else{
		sprintf(info, "\"Product\"\: \"%s\",", "undefine");
	}

	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"Version\"\: \"%s\",", XX_PRODUCTION_VERSION);
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);
	
	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"ProductTAcode\"\: \"%s\",", tacode);
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"ProductModel\"\: \"%s\",", "Nokia T10");
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"AntiRollback_HW\"\: \"%s\",", ANTIROLLBACK_HW);
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"AntiRollback_vbmeta\"\: \"%s\",", ANTIROLLBACK_VBMETA);
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"AntiRollback_vbmeta_system\"\: \"%s\",", ANTIROLLBACK_VBMETA_SYSTEM);
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(simslot_buf, 0x0, sizeof(simslot_buf));
	get_status_simslot(simslot_buf,&simslot_buf_len);
	if (!strncmp(simslot_buf,"single", sizeof("single"))){
		memset(info, 0x0, sizeof(info));
		memset(tembuf, 0x0, sizeof(tembuf));
	//	ret = common_raw_read("protect_data", (uint64_t )XX_IMEI1_LEN, (uint64_t )XX_IMEI1_OFFSET, tembuf);

	//	if(0 != ret)
		//	debugf("%s:%d common raw read return%d\r\n",__func__, __LINE__, ret);
//		sprintf(info, "\"IMEI0\"\: \"%s\",", get_product_imei1());
		sprintf(info, "\"IMEI0\"\: \"%s\",", tempword);
		str_len = strlen(info);
		info[str_len] = '\0';
		xx_fastboot_info(info);
	}
	else if (!strncmp(simslot_buf,"dual", sizeof("dual"))){
		memset(info, 0x0,sizeof(info));
		memset(tembuf, 0x0, sizeof(tembuf));
	//	ret = common_raw_read("protect_data", (uint64_t )XX_IMEI1_LEN, (uint64_t )XX_IMEI1_OFFSET, tembuf);

//		if(0 != ret)
//			debugf("%s:%d common raw read return%d\r\n",__func__, __LINE__, ret);
//		sprintf(info, "\"IMEI0\"\: \"%s\",", get_product_imei1());
		sprintf(info, "\"IMEI0\"\: \"%s\",", tempword);
		str_len = strlen(info);
		info[str_len] = '\0';
		xx_fastboot_info(info);

		memset(info, 0x0,sizeof(info));
		memset(tembuf, 0x0, sizeof(tembuf));
	//	ret = common_raw_read("protect_data", (uint64_t )XX_IMEI2_LEN, (uint64_t )XX_IMEI2_OFFSET, tembuf);

//		if(0 != ret)
//			debugf("%s:%d common raw read return%d\r\n",__func__, __LINE__, ret);
//		sprintf(info, "\"IMEI1\"\: \"%s\",", get_product_imei2());
		sprintf(info, "\"IMEI1\"\: \"%s\",", tempword);
		str_len = strlen(info);
		info[str_len] = '\0';
		xx_fastboot_info(info);
	}
	memset(info, 0x0,sizeof(info));
	sprintf(info, "\"POWP\"\: \"%d\",", POWP_flag);	
	str_len = strlen(info);
	info[str_len] = '\0';
	xx_fastboot_info(info);

	memset(info, 0x0,sizeof(info));
#ifdef DEBUG
    sprintf(info, "\"SU\"\: \"%s\",", "1");
#else
    sprintf(info, "\"SU\"\: \"%s\",", "0");
#endif
	str_len = strlen(info);
    info[str_len] = '\0';
    xx_fastboot_info(info);

    memset(info, 0x0,sizeof(info));
    sprintf(info, "\"Locked\"\: \"%d\",", get_lock_status() == VBOOT_STATUS_LOCK);
    str_len = strlen(info);
    info[str_len] = '\0';
    xx_fastboot_info(info);

    memset(info, 0x0,sizeof(info));
	unsigned int t_lcs __attribute__((aligned(4096))) = 0;
	ret = get_lcs(&t_lcs);
    sprintf(info, "\"Secure\"\: \"%d\",", 0 == ret && 5 == t_lcs);
	//sprintf(info, "\"Secure\"\: \"%d\",", temp_int);
    str_len = strlen(info);
    info[str_len] = '\0';
    xx_fastboot_info(info);


    xx_fastboot_info("}");
    fastboot_okay("");
}
void show_oem_repair_usage() {
    xx_fastboot_info("Usages:fastboot oem repair [psn|imei1|imei2|meid|meid2|wallpapered|skuid|wifiaddr|btaddr|hef] [set|get]");
    xx_fastboot_info("Example:fastboot oem repair wallpapered set 0x1");
    xx_fastboot_info("Example:fastboot oem repair wallpapered get");
    fastboot_fail("error command");
}

void show_oem_repair_response(const char *type,unsigned char *value)
{
	char response[MAX_RSP_SIZE] = {};
        snprintf(response, sizeof(response), "%s=%s", type, value);

        xx_fastboot_info(response);
}

int oem_repair_handle(const char *op,const char *type,unsigned char *value)
{
	int ret = -1;
	int hardware_level = 1;//sprd_get_hardwareid_info();
	debugf("oem_repair_handle %d\n", hardware_level);
	if(!strcmp(op, "set")){
		if(!strcmp(type, "skuid") || !strcmp(type, "sku") || !strcmp(type, "tacode") ||
		!strcmp(type, "colorid") || !strcmp(type, "wallpapered") || !strcmp(type, "hef")|| !strcmp(type, "cali")) {
			if(hardware_level<=1){
				ret = oem_repair_write_mmc_ex(type,value);
			}else{
				ret = write_protect_data_ex(type,value);
			}
		}else if(!strcmp(type, "psn")){
			debugf("oem_repair_handle set psn  [%s][%d]  \n", value,strlen(value));
			ret = set_product_sn(value, !value ? 0 : strlen(value));
		}else{		
			ret = write_protect_data_ex(type,value);
		}
	}else if(!strcmp(op, "get")){
		if(!strcmp(type, "skuid") || !strcmp(type, "sku") || !strcmp(type, "tacode") ||
		!strcmp(type, "colorid") || !strcmp(type, "wallpapered") || !strcmp(type, "hef")|| !strcmp(type, "cali")) {
			if(hardware_level<=1){
				ret = oem_repair_read_mmc_ex(type,value,READ_MMC_LEN_AUTO);
			}else{
				ret = read_protect_data_ex(type,value,READ_Protect_data_LEN_AUTO);
			}
		}else if(!strcmp(type, "psn")){
			//ret = set_product_sn(value, !value ? 0 : strlen(value))
			char psn[MISCDATA_PHONE_SN_DATA_LEN + 1] = {0};
			get_product_sn();
			get_product_sn_temp(psn);
			debugf("oem_repair_handle 1 get psn =%s,len=%d\n", psn,strlen(psn));
			memcpy(value, psn, strlen(psn));
			debugf("oem_repair_handle 2 get psn =%s\n",value);
			ret=0;
		}else{
			ret = read_protect_data_ex(type,value,READ_Protect_data_LEN_AUTO);
		}
	}
	return ret;
}

void cmd_oem_repair(const char *arg, void *data, unsigned size) {
    debugf("oem reapir [%s]\n", arg);
    if(!arg) {
        show_oem_repair_usage();
        return;
    }
    int len = strlen(arg);
    char args[len + 1];
    char *delim = " ";
    char *sp = NULL;
    char *type = NULL;
    char *op = NULL;
    char value_buf[64] = {};
    char *value = value_buf;
    strncpy(args, arg, len);
    args[len] = '\0';  // don't remove this or will case error
    debugf("args [%s]\n", args);
    type = strtok_r(args, delim, &sp);
    if (!type){
        show_oem_repair_usage();
        return;
    }
    debugf("oem repair type is %s\n", type);
    op = strtok_r(NULL, delim, &sp);
    if (!op){
        show_oem_repair_usage();
        return;
    }
    debugf("oem repair operation is %s\n", op);
    if(!strcmp(op, "set")){
        value = strtok_r(NULL, delim, &sp);
        if (value == NULL) {
            show_oem_repair_usage();
            return;
        }
        debugf("oem repair set value is [%s]\n", value);
        show_oem_repair_response(type, value);

        if(!oem_repair_handle(op,type,value)) {
            fastboot_okay("");
        }else{
            fastboot_fail("oem repair set failed");
        }
    }else if(!strcmp(op, "get")){

        if(!oem_repair_handle(op,type,value)) {
            show_oem_repair_response(type,value);
            fastboot_okay("");
        }else{
            fastboot_fail("oem repair get failed");
        }
    } else {
        debugf("oem repair unsupport command");
        fastboot_fail("unsupport command");
    }
}

extern int atoi(const char *src);
void cmd_oem_hef(const char *arg, void *data, unsigned size) {
    int len = strlen(arg);
    char args[len + 1];
    char *delim = " ";
    char *sp = NULL;
    char *op = NULL;
	char read_buf[64];
	memset(read_buf, 0, 64);
    strncpy(args, arg, len);
    args[len] = '\0';  // don't remove this or will case error
    op = strtok_r(args, delim, &sp);

    if(!strcmp(op, "get")){
		//read_protect_data_ex("hef", read_buf, HEF_LEN);
		oem_repair_read_mmc_ex("hef",read_buf,READ_MMC_LEN_AUTO);
		char info_buf[64];
		memset(info_buf, 0, sizeof(info_buf));
		sprintf(info_buf ,"get hef=%s",read_buf);
		//xx_fastboot_info("get hef=");
		xx_fastboot_info(info_buf);
		fastboot_okay("");
    }
	else {
		int op_int=atoi(op);
		debugf("oem hef = %dn",op_int);
		if(op_int>=0 && op_int <=65535){
			oem_repair_write_mmc_ex("hef",op);
			xx_fastboot_info("set success to hef");
			fastboot_okay("");
		}else{
        	debugf("oem hef unsupport command\n");
        	fastboot_fail("unsupport command");
		}
    }
}

static int equalsymbols(char *s, int len)
{
    int cnt = 0;

    while (s[--len] == '=' && len > 0)
        cnt++;

    return cnt;
}


static void cmd_oem_permission(const char *arg, void *data, unsigned size)
{

	fb_cmd_oem_permission(arg,data,size);

	fastboot_okay("");
}

void cmd_oem_zeroflag(const char *arg, void *data, unsigned size) {
	char subcmd[64];
	const char *delim = " ";
	int ret = -1;

	memset(subcmd, 0, sizeof(subcmd));
	strcpy(subcmd, strtok(arg, delim));

	if(!strcmp(subcmd, "set")){
	//	ret = set_zeroflag(0x55);
		xx_fastboot_info("set success");
	}else if(!strcmp(subcmd, "clr")){
	//	ret = set_zeroflag(0x22);
		xx_fastboot_info("clr success");
	}

	fastboot_okay("");
}

#if 0
void cmd_get_zeroflag(const char *arg, void *data, unsigned size) {
	unsigned char zeroflag = 0;
	char test[10] = {};
	int ret;

	ret = get_zeroflag(&zeroflag);

	sprintf(test,"0x%x",zeroflag);
	xx_fastboot_info(test);
	fastboot_okay("");
}
#endif


void cmd_oem_sw_pub_key(const char *arg, void *data, unsigned size)
{
	int i;

	upload_len = SW_PUB_KEY_LEN;
	memset(upload_buf,0,sizeof(upload_buf));

	for(i = 0; i < upload_len; i++)
	      upload_buf[i] = sw_pub_key[i];

	fastboot_okay("");
}

void cmd_oem_getpermissions(const char *arg, void *data, unsigned size) {
	switch (fastboot_mode_flag) {
		case MODE_FASTBOOT_BASIC:
			xx_fastboot_info("permission=None");
			break;
		case MODE_FASTBOOT_FLASH:
			xx_fastboot_info("permission=flash");
			break;
		case MODE_FASTBOOT_REPAIR:
			xx_fastboot_info("permission=flash | repair");
			break;
		case MODE_FASTBOOT_SIMLOCK:
			xx_fastboot_info("permission=flash | simlock");
			break;
		case MODE_FASTBOOT_FACTORY:
			xx_fastboot_info("permission=factory");
			break;
		default:
			fastboot_fail("mode error!!!");
			return;
	}
	fastboot_okay("");
}

void cmd_oem_powp_xx_enable(const char *arg, void *data, unsigned size)
{
	int ret = -1;
	char powp_enable[MISCDATA_POWP_DATA_LEN] = {0};

	ret = oem_repair_write_mmc_ex("powp",powp_enable);
	if(ret){
		fastboot_fail("clear powp bin fail");
	}

	fastboot_okay("");
}
#ifdef CONFIG_EMMC_WP
extern 		ulong mmc_set_pwr_wp(int dev_num, lbaint_t start, int grp_cnt);
#endif
#define EMMC  0
void cmd_oem_powp_enable(const char *arg, void *data, unsigned size)
{
	int ret = -1;
	char powp_enable[MISCDATA_POWP_DATA_LEN] = {0};

	ret = oem_repair_write_mmc_ex("powp",powp_enable);
	if(ret){
		fastboot_fail("clear powp bin fail");
	}else{
		#ifdef CONFIG_EMMC_WP
		ret = mmc_set_pwr_wp(EMMC,0x00008000,1);  //1 powp enable,protect data
		#endif
		if (ret) {
			fastboot_fail("write powpflag fail");
        }else{
			fastboot_okay("");
		}
		//udelay(500);
		usb_driver_exit();
		/* the last time to write log before reboot */
		//write_log_last();
		reboot_devices(CMD_FASTBOOT_MODE);
	}
}

void oem_fastboot_register_commands(void) {
	int i;
	struct fastboot_cmd_desc cmd_list[] = {

		{ "oem getsecurityversion", cmd_oem_getsecurityversion },
		{ "oem getdllname", cmd_oem_getdllname },
		{ "oem auth_start", cmd_oem_auth_start },
		{ "oem permission",cmd_oem_permission },
		{ "oem getpermissions",cmd_oem_getpermissions },
		{ "oem repair", cmd_oem_repair },
		{ "oem hef", cmd_oem_hef },
		{ "oem get_devinfo", cmd_oem_get_devinfo },
		{ "oem powp_enable", cmd_oem_powp_enable },
		{ "oem powp_xx_enable", cmd_oem_powp_xx_enable },
		{ "oem sw_pub_key", cmd_oem_sw_pub_key },


		{ "oem factory_auth_start", cmd_oem_factory_auth_start },
		{ "oem zeroflag", cmd_oem_zeroflag },
		{ "oem enter_calibration", cmd_oem_enter_calibration },
#ifdef XX_OEM_TEST
		{ "oem test", cmd_oem_test },
#endif

	};

	int cmds_cnt = sizeof(cmd_list) / sizeof(cmd_list[0]);
	for (i = 0; i < cmds_cnt; i++) {
		fastboot_register(cmd_list[i].name, cmd_list[i].cb);
	}
}



#endif


