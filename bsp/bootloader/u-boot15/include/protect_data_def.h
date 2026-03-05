/*
 *PROTECT_DATA_DEF_H - use field defined on partition of 'protect_data'
 *
 *  Copyright (C) 2021 Unisoc Communications Inc.
 *  History:
 *      Tue Feb 9 10:10:36 2021 zhenxiong.lai
 *      Description
 *        
 */

#ifndef __PROTECT_DATA_DEF_H__
#define __PROTECT_DATA_DEF_H__


#define READ_Protect_data_LEN_AUTO -1

/*0~31	PHONE SN     */
#define PHONE_SN_OFFSET	0
#define PHONE_SN_LEN	32

#define SKUID_OFFSET	32
#define SKUID_LEN		12

/*44~44	Color ID   */
#define Color_ID_OFFSET	44
#define Color_ID_LEN	1

/*45~56	TA Code   */
#define TA_Code_OFFSET	45
#define TA_Code_LEN		12

#define HEF_OFFSET	825
#define HEF_LEN		1

#define    XX_IMEI1_OFFSET   (57+256*0)
#define    XX_IMEI1_LEN   256
#define    XX_IMEI2_OFFSET   (57+256*1)
#define    XX_IMEI2_LEN   256

int read_protect_data_ex(const char *type,unsigned char *buf,int len);
int write_protect_data_ex(const char *type,unsigned char *buf);

#endif /* __PROTECT_DATA_DEF_H__ */

