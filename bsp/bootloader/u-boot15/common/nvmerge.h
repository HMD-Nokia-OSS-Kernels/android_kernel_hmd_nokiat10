#ifndef __NV_MERGE_CFG_H__
#define __NV_MERGE_CFG_H__


/*
 * This h file is automatically generated. Please do not modify anything in this file.
 */


typedef unsigned char        BOOLEAN;
typedef unsigned char        uint8;
typedef unsigned short       uint16;
typedef unsigned int         uint32;
typedef signed char          int8;
typedef signed short         int16;
typedef signed int           int32;
#define TRUE     1
#define FALSE    0
#define NV_SIZE_MAX    0x80000
#define BACKUP_NUM_MAX   100
#define INVALID_ID   0xffff


typedef struct _NVITEM_CFG { /* Information of every item */
    char               name[50];
    unsigned int       id;
} NVITEM_CFG;


NVITEM_CFG nv_cfg[100] = {
{"GSM_Agc_Cali", 0x4},
{"Calibration", 0x2},
{"IMEI", 0x5},
{"IMEI2", 0x179},
{"IMEI3", 0x186},
{"IMEI4", 0x1e4},
{"TD_Calibration", 0x516},
{"W_Calibration", 0x12d},
{"C_Calibration", 0x133},
{"LTE_Calibration", 0xa05},
{"LTE_Cali_Band1", 0x9c4},
{"LTE_Cali_Band2", 0xa04},
{"LTE_Cali_Band3", 0x9c8},
{"LTE_Cali_Band4", 0x9c9},
{"LTE_Cali_Band5", 0x9ca},
{"LTE_Cali_Band6", 0x9cb},
{"LTE_Cali_Band7", 0x9cc},
{"LTE_Cali_Band8", 0x9cd},
{"LTE_Cali_Band9", 0x9ce},
{"LTE_Cali_Band10", 0x9cf},
{"LTE_Cali_Band11", 0x9d0},
{"LTE_Cali_Band12", 0x9d1},
{"LTE_Cali_Band13", 0x9d2},
{"LTE_Cali_Band14", 0x9d3},
{"LTE_Cali_Band15", 0x9d4},
{"LTE_Cali_Band16", 0x9d5},
{"LTE_Cali_Band17", 0x9d6},
{"LTE_Cali_Band18", 0x9d7},
{"LTE_Cali_Band19", 0xa01},
{"LTE_Cali_Band20", 0xa02},
{"LTE_Cali_Band21", 0xa08},
{"LTE_Cali_Band22", 0xa09},
{"LTE_Cali_Band23", 0xa0a},
{"AFC", 0x9c7},
{"SIMLOCK_SIGN", 0x1a3},
{"SIMLOCK_PK", 0x1a4},
{"SIMLOCK_CUSTOMIZE_DATA", 0x1f0},
{"SIMLOCK_USER_DATA", 0x1f1},
{"SIMLOCK_NVCONTROL_KEY", 0x1f2},
{"SIMLOCK_KEY", 0x1f4},
{"SIMLOCK_CFG", 0x7e4},
{"SUBSIDY_BLOB", 0x91b},
{"SUBSIDY_PUBKEY", 0x91d},
{"SECURITY_DATA_PK", 0x91e},
{"SECURITY_DATA_SIGN", 0x91f},
{"PMIC_AFC_CALI", 0xa3c},
{"GSM_rf_8psk_tx_gain_table", 0xaa3},
{"MEID1", 0x1e5},
{"MEID2", 0x1e6},
{"NV_CARLIBRATION_CRC", 0x1ae},
{"IMEI_SIGN", 0x1a6},
};


#endif //__NV_MERGE_CFG_H__
