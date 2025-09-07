/****************************************************************************************************************
@文件名称：timer.c
@功能说明：初始化定时器3 及定时器3中断服务函数 用于时基
@版    本:V1.0.0
@编    写:
@修改日志:
****************************************************************************************************************/
#include "timer.h"
#include "rs485.h"
#include "led.h"
#include "demo.h"

volatile uint16_t msCount = 0;
volatile uint8_t flag_100ms = 0;
volatile uint8_t flag_200ms = 0;
volatile uint8_t flag_1000ms = 0;
volatile uint8_t flag_2500ms = 0;
volatile uint8_t flag_4000ms = 0;
u8 i=0,j=0,k=0,l=0;
static uint16_t rs485_wait_ms=0;
volatile u32 g_ms = 0;
/***************************************************************************************************************
@函数名称：定时器3初始化设置函数
@入口参数：arr->自动重装值
		   psc->时钟除数 预分频值
@出口参数：无
@功能说明：初始化定时器3
***************************************************************************************************************/
void TIMER3_Init(unsigned int arr,unsigned int psc)
{
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);//--------------使能TIM3时钟 

	TIM_TimeBaseStructure.TIM_Period = arr;//---------------------------自动重装寄存器的值 
	TIM_TimeBaseStructure.TIM_Prescaler =psc;//-------------------------时钟除数预分频的值 	
	TIM_TimeBaseStructure.TIM_ClockDivision = 0;//----------------------时钟分割 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;//-------向上计数模式 
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);//-------------------初始TIM3时基 
 
	TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE );//-------------------------使能TIME3中断 充许更新中断 

	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;//-------------------中断选择TIM3 
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;//---------占先优先级0 
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;//----------------分组4时无效
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;//-------------------IRQ通道使能 
	NVIC_Init(&NVIC_InitStructure);//-----------------------------------初始化NVIC寄存器

	TIM_Cmd(TIM3, ENABLE);//--------------------------------------------使能TIM3外设
}
/***************************************************************************************************************
@函数名称：定时器3中断处理函数
@入口参数：无
@出口参数：无
@功能说明：每次进入中断置位时基标志 同时翻转LED1状态 用于提示程序工作状态
***************************************************************************************************************/


void TIM3_IRQHandler(void)
{
	
    if(TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)
    {
				g_ms++;  // ★ 每1ms自增一次，全局时间戳
				if (RS485Busy) 
				{
					if (++rs485_wait_ms > 150) { RS485Busy=0; rs485_wait_ms=0; } // ★自愈
				} 
				else 
				{
					rs485_wait_ms=0;
				}
        UartRxMonitor(1);  // 空闲检测，执行快速函数
        msCount++;
        if(msCount >= 100)
        {
					msCount = 0;
					i++;//200ms
					j++;//1000ms
					k++;//2500ms
					l++;//4000ms
					
					flag_100ms = 1;// 置位100ms标志
					if(i>=2)
					{
						flag_200ms = 1;// 置位200ms标志
						i = 0;
					}
					if(j>=10)
					{
						flag_1000ms = 1;// 置位1000ms标志
						j = 0;
					}
					if(k>=25)
					{
						flag_2500ms = 1;// 置位2500ms标志
						k = 0;
					}
					if(l>=40)
					{
						flag_4000ms = 1;// 置位4000ms标志
						l = 0;
					}
        }
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
    }
}

//void TIM3_IRQHandler(void)  
//{
//	if(TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)//----------------检查中断源是否为TIM3
//	{
//		UartRxMonitor(1);
//		work(500);
//		LedPoint(500);//-----------------------------------------------LED指示灯周期闪烁
//		
//		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);//------------------清除TIM3中断
//	}
//}
