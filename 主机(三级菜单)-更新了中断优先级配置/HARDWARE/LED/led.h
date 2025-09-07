#ifndef __LED_H
#define __LED_H	 

#include "sys.h"

/* 根据实际的硬件连接更改下面这几项即可 */
#define LED_PROT	GPIOC					//LED端口
#define LED_PIN		GPIO_Pin_13				//LED引脚
#define LED_RCC		RCC_APB2Periph_GPIOC	//LED->GPIO时钟
#define LED 		PCout(13)				//PC.13

void LED_Init(void);						//申明初始化函数
void LedPoint(void);					//led闪烁处理函数

		 				    
#endif
