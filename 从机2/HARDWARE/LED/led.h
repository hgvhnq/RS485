#ifndef __LED_H
#define __LED_H	 

#include "sys.h"

/* 根据实际的硬件连接更改下面这几项即可 */

#define LED_PROT	GPIOC					//LED端口
#define LED_PIN		GPIO_Pin_13				//LED引脚
#define LED_PIN2	GPIO_Pin_14				//LED2引脚
#define LED_PIN3	GPIO_Pin_12				//LED3引脚
#define LED_RCC		RCC_APB2Periph_GPIOC	//LED->GPIO时钟
#define LED_RCC3	RCC_APB2Periph_GPIOB	//LED3->GPIO时钟
#define LED 		PCout(13)				//PC.13
#define LED2 		PCout(14)				//PC.14
#define LED3 		PBout(12)				//PB.12

#define LED3_ON   GPIO_SetBits(GPIOB,LED_PIN3)	
#define LED3_OFF  GPIO_ResetBits(GPIOB,LED_PIN3)	




void LED_Init(void);						//声明初始化函数

void LED3_State(uint8_t LED3_state);

void LedPoint(u16 uiCycle);					//led闪烁处理函数

		 				    
#endif
