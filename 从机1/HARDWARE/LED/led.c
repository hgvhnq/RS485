
/* 头文件 */
#include "led.h"

uint8_t LED3_state;

/****************************************************************************************************
 * 函数名称： void LED_Init(void)
 * 入口参数：无
 * 返回  值：无
 * 功能说明：初始化LED灯对应的GPIO引脚
 * 			 设置为推挽输出，IO翻转速度为50MHz
 *			 使用库函数实现，结合硬件原理
 *			 在led.h中有具体的定义
 *			 如硬件连接不同，可在led.h中更改即可
 ***************************************************************************************************/

void LED_Init(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;

	// 同时使能GPIOC、GPIOB时钟和复用时钟（包含LED3所需的GPIOB时钟）
	RCC_APB2PeriphClockCmd(LED_RCC | LED_RCC3 | RCC_APB2Periph_AFIO, ENABLE);
	
	// 引脚重映射：将PB.3、PB.4、PA15用作普通IO口
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE); 	
		
	// 初始化LED（PC13）
	GPIO_InitStructure.GPIO_Pin = LED_PIN;				
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 	// 推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	// 50MHz速度
	GPIO_Init(LED_PROT, &GPIO_InitStructure);			// 初始化GPIOC
	
	// 初始化LED2（PC14）
	GPIO_InitStructure.GPIO_Pin = LED_PIN2;				
	GPIO_Init(LED_PROT, &GPIO_InitStructure);			// 复用相同配置，继续初始化GPIOC
	
	// 初始化LED3（PB12）
	GPIO_InitStructure.GPIO_Pin = LED_PIN3;				// 切换为LED3引脚
	GPIO_Init(GPIOB, &GPIO_InitStructure);				// 初始化GPIOB（LED3所在端口）
	
	// 设置初始电平（根据实际电路需求，这里保持与原逻辑一致）
	GPIO_SetBits(LED_PROT, LED_PIN);		// LED默认高电平（关闭）
	GPIO_ResetBits(LED_PROT, LED_PIN2);	// LED2默认低电平（关闭）
	GPIO_ResetBits(GPIOB, LED_PIN3);		// LED3默认低电平（关闭）
}

void LED3_State(uint8_t LED3_state)
{
	if(LED3_state)
	{
		LED3_ON;
	}
	else
	{
		LED3_OFF;
	}
}
/****************************************************************************************************
 * 函数名称： void LedPoint(u16 uiCycle)
 * 入口参数：u16 uiCycle
 * 返回  值：无
 * 功能说明：led周期闪烁处理函数，在定时器中调用，uiCycle的值 = 定时器中断的周期
 ***************************************************************************************************/
void LedPoint(u16 uiCycle)
{
	static u16 uiCnt = 0;
	
	uiCnt ++;
	if (uiCnt == uiCycle)
	{
		uiCnt = 0;
		LED ^= 1;
	}
}


/* END */
 
