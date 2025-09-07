#include "stm32f10x.h"                  // Device header
#include "AT24C02.h"
#include "delay.h"
#include "IIC.h"

extern u8 auto_slave;

extern uint16_t light_high;
extern uint16_t light_low;

extern uint16_t soilHumi_high;
extern uint16_t soilHumi_low;

extern uint16_t co2_high;
extern uint16_t co2_low;

extern float airTemp_high;
extern float airTemp_low;

extern uint16_t airHumi_high;
extern uint16_t airHumi_low;


//本地静态缓存
static struct {
    u16 light_h,   light_l;
    u16 soil_h_h,  soil_h_l;
    u16 co2_h,     co2_l;
    u16 air_humi_h, air_humi_l;
    u16 air_temp_h_x10, air_temp_l_x10;
    u8  auto_slave;
} s_limits;

/*******************************************************************************
* 函 数 名         : AT24CXX_Init
* 函数功能		   : AT24CXX初始化
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
void AT24CXX_Init(void)
{
	IIC_Init();//IIC初始化
}

/*******************************************************************************
* 函 数 名         : AT24CXX_ReadOneByte
* 函数功能		   : 在AT24CXX指定地址读出一个数据
* 输    入         : ReadAddr:开始读数的地址 
* 输    出         : 读到的数据
*******************************************************************************/
u8 AT24CXX_ReadOneByte(u16 ReadAddr)
{				  
	u8 temp=0;		  	    																 
    IIC_Start();  
	if(EE_TYPE>AT24C16)
	{
		IIC_Send_Byte(0XA0);	   //发送写命令
		IIC_Wait_Ack();
		IIC_Send_Byte(ReadAddr>>8);//发送高地址	    
	}
	else 
	{
		IIC_Send_Byte(0XA0+((ReadAddr/256)<<1));   //发送器件地址0XA0,写数据
	} 	   
	IIC_Wait_Ack(); 
    IIC_Send_Byte(ReadAddr%256);   //发送低地址
	IIC_Wait_Ack();	    
	IIC_Start();  	 	   
	IIC_Send_Byte(0XA1);           //进入接收模式			   
	IIC_Wait_Ack();	 
    temp=IIC_Read_Byte(0);		   
    IIC_Stop();//产生一个停止条件	    
	return temp;
}

/*******************************************************************************
* 函 数 名         : AT24CXX_WriteOneByte
* 函数功能		   : 在AT24CXX指定地址写入一个数据
* 输    入         : WriteAddr  :写入数据的目的地址 
					 DataToWrite:要写入的数据
* 输    出         : 无
*******************************************************************************/
void AT24CXX_WriteOneByte(u16 WriteAddr,u8 DataToWrite)
{				   	  	    																 
    IIC_Start();  
	if(EE_TYPE>AT24C16)
	{
		IIC_Send_Byte(0XA0);	    //发送写命令
		IIC_Wait_Ack();
		IIC_Send_Byte(WriteAddr>>8);//发送高地址	  
	}
	else 
	{
		IIC_Send_Byte(0XA0+((WriteAddr/256)<<1));   //发送器件地址0XA0,写数据
	} 	 
	IIC_Wait_Ack();	   
    IIC_Send_Byte(WriteAddr%256);   //发送低地址
	IIC_Wait_Ack(); 	 										  		   
	IIC_Send_Byte(DataToWrite);     //发送字节							   
	IIC_Wait_Ack();  		    	   
    IIC_Stop();//产生一个停止条件 
		delay_ms(10);	 
}

/*******************************************************************************
* 函 数 名         : AT24CXX_WriteLenByte
* 函数功能		   : 在AT24CXX里面的指定地址开始写入长度为Len的数据
					 用于写入16bit或者32bit的数据
* 输    入         : WriteAddr  :写入数据的目的地址 
					 DataToWrite:要写入的数据
					 Len        :要写入数据的长度2,4
* 输    出         : 无
*******************************************************************************/
void AT24CXX_WriteLenByte(u16 WriteAddr,u32 DataToWrite,u8 Len)
{  	
	u8 t;
	for(t=0;t<Len;t++)
	{
		AT24CXX_WriteOneByte(WriteAddr+t,(DataToWrite>>(8*t))&0xff);
	}												    
}

/*******************************************************************************
* 函 数 名         : AT24CXX_ReadLenByte
* 函数功能		   : 在AT24CXX里面的指定地址开始读出长度为Len的数据
					 用于读出16bit或者32bit的数据
* 输    入         : ReadAddr   :开始读出的地址 
					 Len        :要读出数据的长度2,4
* 输    出         : 读取的数据
*******************************************************************************/
u32 AT24CXX_ReadLenByte(u16 ReadAddr,u8 Len)
{  	
	u8 t;
	u32 temp=0;
	for(t=0;t<Len;t++)
	{
		temp<<=8;
		temp+=AT24CXX_ReadOneByte(ReadAddr+Len-t-1); 	 				   
	}
	return temp;												    
}

/*******************************************************************************
* 函 数 名         : AT24CXX_Check
* 函数功能		   : 检查AT24CXX是否正常
* 输    入         : 无
* 输    出         : 1:检测失败，0:检测成功
*******************************************************************************/
u8 AT24CXX_Check(void)
{
	u8 temp;
	temp=AT24CXX_ReadOneByte(255);//避免每次开机都写AT24CXX			   
	if(temp==0x36)return 0;		   
	else//排除第一次初始化的情况
	{
		AT24CXX_WriteOneByte(255,0X36);
	    temp=AT24CXX_ReadOneByte(255);	  
		if(temp==0X36)return 0;
	}
	return 1;											  
}

/*******************************************************************************
* 函 数 名         : AT24CXX_Read
* 函数功能		   : 在AT24CXX里面的指定地址开始读出指定个数的数据
* 输    入         : ReadAddr :开始读出的地址 对24c02为0~255
					 pBuffer  :数据数组首地址
					 NumToRead:要读出数据的个数
* 输    出         : 无
*******************************************************************************/
void AT24CXX_Read(u16 ReadAddr,u8 *pBuffer,u16 NumToRead)
{
	while(NumToRead)
	{
		*pBuffer++=AT24CXX_ReadOneByte(ReadAddr++);	
		NumToRead--;
	}
} 

/*******************************************************************************
* 函 数 名         : AT24CXX_Write
* 函数功能		   : 在AT24CXX里面的指定地址开始写入指定个数的数据
* 输    入         : WriteAddr :开始写入的地址 对24c02为0~255
					 pBuffer  :数据数组首地址
					 NumToRead:要读出数据的个数
* 输    出         : 无
*******************************************************************************/
void AT24CXX_Write(u16 WriteAddr,u8 *pBuffer,u16 NumToWrite)
{
	while(NumToWrite--)
	{
		AT24CXX_WriteOneByte(WriteAddr,*pBuffer);
		WriteAddr++;
		pBuffer++;
	}
}


/* ===== 写/读 两字节（u16），低字节在前 ===== */
void EE_WriteU16(u16 addr, u16 v)
{
    AT24CXX_WriteOneByte(addr,     (u8)(v & 0xFF));
    AT24CXX_WriteOneByte(addr + 1, (u8)((v >> 8) & 0xFF));
}
u16 EE_ReadU16(u16 addr)
{
    u16 lo = AT24CXX_ReadOneByte(addr);
    u16 hi = AT24CXX_ReadOneByte(addr + 1);
    return (u16)((hi << 8) | lo);
}

/* ===== 温度（float ℃）与“0.1℃整型”互转 ===== */
u16 TempToTenths(float c)
{
    /* 四舍五入到 0.1℃，并转为无符号（阈值通常不需要负温度） */
    if (c >= 0.0f) return (u16)(c * 10.0f + 0.5f);
    /* 若你可能有负温度，可自行改为有符号存储 */
    return 0;
}
float TenthsToTemp(u16 t)
{
    return ((float)t) / 10.0f;
}

/* ================= 对外实现 ================= */
void LimitsCache_Init(void)
{
    /* 上电：把 EEPROM 的值拷到缓存，同时同步 auto_slave 到全局变量 */
    s_limits.light_h        = EE_ReadU16(EE_ADDR_LIGHT_H);
    s_limits.light_l        = EE_ReadU16(EE_ADDR_LIGHT_L);
    s_limits.soil_h_h       = EE_ReadU16(EE_ADDR_SOILHUMI_H);
    s_limits.soil_h_l       = EE_ReadU16(EE_ADDR_SOILHUMI_L);
    s_limits.co2_h          = EE_ReadU16(EE_ADDR_CO2_H);
    s_limits.co2_l          = EE_ReadU16(EE_ADDR_CO2_L);
    s_limits.air_temp_h_x10 = EE_ReadU16(EE_ADDR_AIRTEMP_H_T);
    s_limits.air_temp_l_x10 = EE_ReadU16(EE_ADDR_AIRTEMP_L_T);
    s_limits.air_humi_h     = EE_ReadU16(EE_ADDR_AIRHUMI_H);
    s_limits.air_humi_l     = EE_ReadU16(EE_ADDR_AIRHUMI_L);
    s_limits.auto_slave     = AT24CXX_ReadOneByte(EE_ADDR_AUTO_SLAVE) ? 1 : 0;

    auto_slave = s_limits.auto_slave;   /* 同步到你现有的全局变量 */
}

/* ====== setter（云端下发时用）——写 EEPROM + 刷缓存（简单直接）====== */
void Limits_Set_LightHigh(u16 v){ s_limits.light_h = v; EE_WriteU16(EE_ADDR_LIGHT_H, v); }
void Limits_Set_LightLow (u16 v){ s_limits.light_l = v; EE_WriteU16(EE_ADDR_LIGHT_L, v); }

void Limits_Set_SoilHumiHigh(u16 v){ s_limits.soil_h_h = v; EE_WriteU16(EE_ADDR_SOILHUMI_H, v); }
void Limits_Set_SoilHumiLow (u16 v){ s_limits.soil_h_l = v; EE_WriteU16(EE_ADDR_SOILHUMI_L, v); }

void Limits_Set_CO2High(u16 v){ s_limits.co2_h = v; EE_WriteU16(EE_ADDR_CO2_H, v); }
void Limits_Set_CO2Low (u16 v){ s_limits.co2_l = v; EE_WriteU16(EE_ADDR_CO2_L, v); }

void Limits_Set_AirHumiHigh(u16 v){ s_limits.air_humi_h = v; EE_WriteU16(EE_ADDR_AIRHUMI_H, v); }
void Limits_Set_AirHumiLow (u16 v){ s_limits.air_humi_l = v; EE_WriteU16(EE_ADDR_AIRHUMI_L, v); }

void Limits_Set_AirTempHigh_x10(u16 v_x10){ s_limits.air_temp_h_x10 = v_x10; EE_WriteU16(EE_ADDR_AIRTEMP_H_T, v_x10); }
void Limits_Set_AirTempLow_x10 (u16 v_x10){ s_limits.air_temp_l_x10 = v_x10; EE_WriteU16(EE_ADDR_AIRTEMP_L_T, v_x10); }

void Limits_Set_AutoSlave(u8 v0)
{
    u8 v = v0 ? 1 : 0;
    s_limits.auto_slave = v;
    auto_slave = v;  /* 同步全局变量 */
    AT24CXX_WriteOneByte(EE_ADDR_AUTO_SLAVE, v);

    /* 若当前在菜单页，则刷新“Mode:” 行显示 */
    UI_OnAutoModeChanged();
}

/* ================= getter（自动控制用） ================= */
u16 Limits_Get_LightHigh(void)      { return s_limits.light_h; }
u16 Limits_Get_LightLow (void)      { return s_limits.light_l; }
u16 Limits_Get_SoilHumiHigh(void)   { return s_limits.soil_h_h; }
u16 Limits_Get_SoilHumiLow (void)   { return s_limits.soil_h_l; }
u16 Limits_Get_CO2High(void)        { return s_limits.co2_h; }
u16 Limits_Get_CO2Low (void)        { return s_limits.co2_l; }
u16 Limits_Get_AirHumiHigh(void)    { return s_limits.air_humi_h; }
u16 Limits_Get_AirHumiLow (void)    { return s_limits.air_humi_l; }
u16 Limits_Get_AirTempHigh_x10(void){ return s_limits.air_temp_h_x10; }
u16 Limits_Get_AirTempLow_x10 (void){ return s_limits.air_temp_l_x10; }

