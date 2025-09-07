#ifndef __TIMER_H
#define __TIMER_H	 

#include "sys.h"


void TIMER3_Init(unsigned int arr,unsigned int psc);//-------------------定时器3初始化函数

extern volatile uint8_t flag_100ms;
extern volatile uint8_t flag_200ms;
extern volatile uint8_t flag_1000ms;
extern volatile uint8_t flag_2500ms;
extern volatile uint8_t flag_4000ms;
extern volatile uint16_t msCount;
extern volatile u32 g_ms;


		 				    
#endif
