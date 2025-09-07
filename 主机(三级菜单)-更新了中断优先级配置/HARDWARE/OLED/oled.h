#ifndef __OLED_H
#define __OLED_H 
#include "sys.h"
#include "stdlib.h"	

/*****************辰哥单片机设计******************
											STM32
 * 文件			:	OLED显示屏h文件                     
 * 版本			: V1.0
 * 日期			: 2024.8.7
 * MCU			:	STM32F103C8T6
 * 接口			:	见代码							
 * BILIBILI	:	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥 

**********************BEGIN***********************/

//----------------OLED端口定义----------------- 
/***************根据自己需求更改****************/
#define OLED_SCL_PROT  			GPIOB      // SCL时钟线所在端口
#define OLED_SCL_PIN				GPIO_Pin_13 // SCL时钟线引脚
#define OLED_SCL_GPIO_CLK   RCC_APB2Periph_GPIOB // SCL端口时钟
#define OLED_SDA_PROT  			GPIOB      // SDA数据线所在端口
#define OLED_SDA_PIN				GPIO_Pin_12 // SDA数据线引脚
#define OLED_SDA_GPIO_CLK   RCC_APB2Periph_GPIOB // SDA端口时钟
/*********************END**********************/

// GPIO操作宏定义
#define OLED_SCL_Clr() GPIO_ResetBits(OLED_SCL_PROT,OLED_SCL_PIN) // 拉低SCL时钟线
#define OLED_SCL_Set() GPIO_SetBits(OLED_SCL_PROT,OLED_SCL_PIN)    // 拉高SCL时钟线

#define OLED_SDA_Clr() GPIO_ResetBits(OLED_SDA_PROT,OLED_SDA_PIN) // 拉低SDA数据线
#define OLED_SDA_Set() GPIO_SetBits(OLED_SDA_PROT,OLED_SDA_PIN)    // 拉高SDA数据线

// 传输模式定义
#define OLED_CMD  0	// 写命令模式
#define OLED_DATA 1	// 写数据模式

// 函数声明

/**
 * @brief 清空指定坐标点
 * @param x: 横坐标 (0~127)
 * @param y: 纵坐标 (0~63)
 */
void OLED_ClearPoint(u8 x,u8 y);

/**
 * @brief 颜色反显控制
 * @param i: 0=正常显示, 1=反色显示
 */
void OLED_ColorTurn(u8 i);

/**
 * @brief 屏幕旋转控制
 * @param i: 0=正常方向, 1=180度旋转
 */
void OLED_DisplayTurn(u8 i);

/**
 * @brief I2C起始信号
 */
void OLED_I2C_Start(void);

/**
 * @brief I2C停止信号
 */
void OLED_I2C_Stop(void);

/**
 * @brief I2C等待应答信号
 */
void OLED_I2C_WaitAck(void);

/**
 * @brief 发送一个字节
 * @param dat: 要发送的数据
 */
void OLED_Send_Byte(u8 dat);

/**
 * @brief 向OLED写入字节
 * @param dat: 要写入的数据
 * @param mode: 写入模式 (OLED_CMD/OLED_DATA)
 */
void OLED_WR_Byte(u8 dat,u8 mode);

/**
 * @brief 开启OLED显示
 */
void OLED_DisPlay_On(void);

/**
 * @brief 关闭OLED显示
 */
void OLED_DisPlay_Off(void);

/**
 * @brief 刷新显存到OLED (更新显示)
 */
void OLED_Refresh(void);

/**
 * @brief 清屏函数
 */
void OLED_Clear(void);

/**
 * @brief 画点函数
 * @param x: 横坐标 (0~127)
 * @param y: 纵坐标 (0~63)
 * @param t: 1=画点, 0=清点
 */
void OLED_DrawPoint(u8 x,u8 y,u8 t);

/**
 * @brief 画线函数
 * @param x1,y1: 起点坐标
 * @param x2,y2: 终点坐标
 * @param mode: 1=实线, 0=清除
 */
void OLED_DrawLine(u8 x1,u8 y1,u8 x2,u8 y2,u8 mode);

/**
 * @brief 画圆函数
 * @param x,y: 圆心坐标
 * @param r: 圆半径
 */
void OLED_DrawCircle(u8 x,u8 y,u8 r);

/**
 * @brief 显示字符
 * @param x,y: 起始坐标
 * @param chr: 要显示的字符
 * @param size1: 字体大小 (8/12/16/24)
 * @param mode: 0=反色显示, 1=正常显示
 */
void OLED_ShowChar(u8 x,u8 y,u8 chr,u8 size1,u8 mode);

/**
 * @brief 显示6x8字符 (快捷函数)
 * @param x,y: 起始坐标
 * @param chr: 要显示的字符
 * @param mode: 0=反色显示, 1=正常显示
 */
void OLED_ShowChar6x8(u8 x,u8 y,u8 chr,u8 mode);

/**
 * @brief 显示字符串
 * @param x,y: 起始坐标
 * @param chr: 字符串指针
 * @param size1: 字体大小 (8/12/16/24)
 * @param mode: 0=反色显示, 1=正常显示
 */
void OLED_ShowString(u8 x,u8 y,u8 *chr,u8 size1,u8 mode);

/**
 * @brief 显示数字
 * @param x,y: 起始坐标
 * @param num: 要显示的数字
 * @param len: 数字位数
 * @param size1: 字体大小
 * @param mode: 0=反色显示, 1=正常显示
 */
void OLED_ShowNum(u8 x,u8 y,u32 num,u8 len,u8 size1,u8 mode);

/**
 * @brief 显示汉字
 * @param x,y: 起始坐标
 * @param num: 汉字在字库中的索引
 * @param size1: 字体大小 (16/24/32/64)
 * @param mode: 0=反色显示, 1=正常显示
 */
void OLED_ShowChinese(u8 x,u8 y,u8 num,u8 size1,u8 mode);

/**
 * @brief 滚动显示汉字
 * @param num: 汉字数量
 * @param space: 滚动间隔
 * @param mode: 0=反色显示, 1=正常显示
 */
void OLED_ScrollDisplay(u8 num,u8 space,u8 mode);

/**
 * @brief 显示图片
 * @param x,y: 起始坐标
 * @param sizex,sizey: 图片尺寸
 * @param BMP: 图片数据数组
 * @param mode: 0=反色显示, 1=正常显示
 */
void OLED_ShowPicture(u8 x,u8 y,u8 sizex,u8 sizey,u8 BMP[],u8 mode);

/**
 * @brief OLED初始化函数
 */
void OLED_Init(void);

#endif

