#ifndef __KEY_H
#define __KEY_H

#include "sys.h"

/* 按键GPIO引脚设置，如需更换其它引脚，修改下面这几项的值即可 */
#define KEY_PORT				GPIOB
#define KEY_enter_Pin		GPIO_Pin_4
#define KEY_back_Pin		GPIO_Pin_5
#define KEY_up_Pin			GPIO_Pin_6
#define KEY_dowm_Pin		GPIO_Pin_7
#define KEY_RCC					RCC_APB2Periph_GPIOB
#define KEY_READ				GPIO_ReadInputDataBit(KEY_PORT,KEY_READ_Pin)				
#define KEY_WRITE  			GPIO_ReadInputDataBit(KEY_PORT,KEY_WRITE_Pin)	

#define PRES_enter		1
#define PRES_back			2
#define PRES_up			  3
#define PRES_down 		4

void KeyInit(void);
u8 KeyScan(unsigned char ucMode);

#endif
