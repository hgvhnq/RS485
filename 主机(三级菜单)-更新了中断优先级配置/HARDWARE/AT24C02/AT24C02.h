#ifndef __AT24C02_H
#define __AT24C02_H

#include "stm32f10x.h" // 包含STM32F10x的设备头文件




#define AT24C01		127
#define AT24C02		255
#define AT24C04		511
#define AT24C08		1023
#define AT24C16		2047
#define AT24C32		4095
#define AT24C64	    8191
#define AT24C128	16383
#define AT24C256	32767  

//开发板使用的是24c02，所以定义EE_TYPE为AT24C02
#define EE_TYPE  AT24C02

/* ===== EEPROM 地址表（低字节在前，高字节在后）===== */
#define EE_ADDR_LIGHT_H       0x01  /* 0x01..0x02 */
#define EE_ADDR_LIGHT_L       0x03  /* 0x03..0x04 */
#define EE_ADDR_SOILHUMI_H    0x05  /* 0x05..0x06 */
#define EE_ADDR_SOILHUMI_L    0x07  /* 0x07..0x08 */
#define EE_ADDR_CO2_H         0x09  /* 0x09..0x0A */
#define EE_ADDR_CO2_L         0x0B  /* 0x0B..0x0C */
#define EE_ADDR_AIRTEMP_H_T   0x0D  /* 0x0D..0x0E  温度×10存 */

#define EE_ADDR_AIRTEMP_L_T   0x11  /* 0x11..0x12 */
#define EE_ADDR_AIRHUMI_H     0x13  /* 0x13..0x14 */
#define EE_ADDR_AIRHUMI_L     0x15  /* 0x15..0x16 */
#define EE_ADDR_AUTO_SLAVE    0x17  /* 单字节 0/1 */

//#define EE_ADDR_AIRTEMP_L_T   0x0F  /* 0x0F..0x10 */
//#define EE_ADDR_AIRHUMI_H     0x11  /* 0x11..0x12 */
//#define EE_ADDR_AIRHUMI_L     0x13  /* 0x13..0x14 */
//#define EE_ADDR_AUTO_SLAVE    0x15  /* 0x15 单字节 0/1 */

u8 AT24CXX_ReadOneByte(u16 ReadAddr);							//指定地址读取一个字节
void AT24CXX_WriteOneByte(u16 WriteAddr,u8 DataToWrite);		//指定地址写入一个字节
void AT24CXX_WriteLenByte(u16 WriteAddr,u32 DataToWrite,u8 Len);//指定地址开始写入指定长度的数据
u32 AT24CXX_ReadLenByte(u16 ReadAddr,u8 Len);					//指定地址开始读取指定长度数据
void AT24CXX_Write(u16 WriteAddr,u8 *pBuffer,u16 NumToWrite);	//从指定地址开始写入指定长度的数据
void AT24CXX_Read(u16 ReadAddr,u8 *pBuffer,u16 NumToRead);   	//从指定地址开始读出指定长度的数据

u8 AT24CXX_Check(void);  //检查器件
void AT24CXX_Init(void); //初始化IIC
/* ===== 写/读 两字节（u16），低字节在前 ===== */
void EE_WriteU16(u16 addr, u16 v);
u16 EE_ReadU16(u16 addr);




/* 上电/启动时调用一次：从 AT24C02 读入缓存，并同步到全局变量 auto_slave */
void LimitsCache_Init(void);

/* —— setter：云端下发时用（自动写 EEPROM + 刷新缓存/变量）—— */
void Limits_Set_LightHigh(u16 v);
void Limits_Set_LightLow (u16 v);
void Limits_Set_SoilHumiHigh(u16 v);
void Limits_Set_SoilHumiLow (u16 v);
void Limits_Set_CO2High(u16 v);
void Limits_Set_CO2Low (u16 v);
void Limits_Set_AirHumiHigh(u16 v);
void Limits_Set_AirHumiLow (u16 v);

/* 温度以“×10 的整数”存取（例如 25.3℃ → 253）*/
void Limits_Set_AirTempHigh_x10(u16 v_x10);
void Limits_Set_AirTempLow_x10 (u16 v_x10);

/* auto_slave: 0/1；会同时触发菜单页 OLED 同步更新（若在页面1） */
void Limits_Set_AutoSlave(u8 v0);

/* —— getter：自动控制比较时用（直接读缓存，不碰 EEPROM）—— */
u16 Limits_Get_LightHigh(void);
u16 Limits_Get_LightLow (void);
u16 Limits_Get_SoilHumiHigh(void);
u16 Limits_Get_SoilHumiLow (void);
u16 Limits_Get_CO2High(void);
u16 Limits_Get_CO2Low (void);
u16 Limits_Get_AirHumiHigh(void);
u16 Limits_Get_AirHumiLow (void);

u16 Limits_Get_AirTempHigh_x10(void);
u16 Limits_Get_AirTempLow_x10 (void);


/* 提供给 limits_cache.c 调用，用于在 auto_slave 变化时刷新菜单的 “Mode:” 行 */
void UI_OnAutoModeChanged(void);   /* 在 menu.c 里实现 */





/* ===== 温度（float ℃）与“0.1℃整型”互转 ===== */
u16 TempToTenths(float c);
float TenthsToTemp(u16 t);


#endif
