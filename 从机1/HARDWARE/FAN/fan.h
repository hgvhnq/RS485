#ifndef __FAN_H
#define	__FAN_H
#include "stm32f10x.h"
#include "delay.h"
#include "sys.h"

/*****************辰哥单片机设计******************
											STM32
 * 文件			:	5V风扇模块h文件                   
 * 版本			: V1.0
 * 日期			: 2024.9.21
 * MCU			:	STM32F103C8T6
 * 接口			:	见代码							
 * BILIBILI	:	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥

**********************BEGIN***********************/


/***************根据自己需求更改****************/
// 风扇模块 GPIO宏定义

#define	FAN_CLK							RCC_APB2Periph_GPIOB

#define FAN_GPIO_PIN 				GPIO_Pin_14

#define FAN_GPIO_PROT 			GPIOB

#define FAN_ON 		GPIO_SetBits(FAN_GPIO_PROT,FAN_GPIO_PIN)
#define FAN_OFF 	GPIO_ResetBits(FAN_GPIO_PROT,FAN_GPIO_PIN)

//extern uint8_t FAN_state = 1;//风扇工作状态：false：关
//															 //				true：开
/*********************END**********************/

void FAN_Init(void);
void FAN_State(uint8_t FAN_state);

#endif



