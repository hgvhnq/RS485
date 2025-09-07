#include "fan.h"

/*****************辰哥单片机设计******************
											STM32
 * 文件			:	5V风扇模块c文件                   
 * 版本			: V1.0
 * 日期			: 2024.9.21
 * MCU			:	STM32F103C8T6
 * 接口			:	见代码							
 * BILIBILI	:	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥

**********************BEGIN***********************/


uint8_t FAN_state;//风扇工作状态：false：关
															 //				true：开
void FAN_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(FAN_CLK, ENABLE ); //配置时钟
	
	GPIO_InitStructure.GPIO_Pin = FAN_GPIO_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_Init(FAN_GPIO_PROT,&GPIO_InitStructure);

	FAN_OFF;
}

void FAN_State(uint8_t FAN_state)
{
	if(FAN_state)
	{
		FAN_ON;
	}
	else
	{
		FAN_OFF;
	}
}
