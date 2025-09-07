#include "led.h"		
#include "key.h"
#include "oled.h"
#include "AT24C02.h"
#include "delay.h"		
#include "sys.h"
#include "usart.h"
#include "timer.h"
#include "rs485.h"
#include "demo.h"
#include "esp8266.h"
#include "onenet.h"
#include "menu.h"


static uint8_t which = 0; // 0->slave1, 1->slave2, 2->limit

u8 auto_slave = 0;

int main(void)
{ 
	uint8_t* dataPtr;
	
	delay_init();	    							//延时函数初始化	  
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);	//设置系统中断优先级分组4	 
	
	uart_init();								//初始化串口1 ，3用于打印调试 波特率为115200
	LED_Init();		  								//初始化LED
	KeyInit();										//初始化按键
	OLED_Init();
	AT24CXX_Init();
	LimitsCache_Init();//把阈值与 auto_slave 读入缓存

	RS485_Init(9600);								//初始化485串口 波物率为9600
	
	ESP8266_Init();
	while(OneNet_DevLink());//接入OneNET
	OneNET_Subscribe();//订阅主题
	
	
	TIMER3_Init(999,71);							//定时器3初始化 周期1ms

	while(1)
	{
		UartDriver();								//串口数据处理

		UI_HandleKeys();
		if(flag_200ms)
    {
        flag_200ms = 0;

				RS485_Scheduler_Task();
			
    }
		if(flag_1000ms)
    {
      flag_1000ms = 0;        
			LedPoint();       // 每 200ms刷新LED状态
/* —— UI 每 1000ms 刷一次可见行（仅数据页、只更新变化的行）—— */
				UI_Tick_1000ms();
			
    }
		
		if (flag_2500ms) 
		{
				flag_2500ms = 0;

				switch (which) {
						case 0:
								OneNet_SendData_slave1();
//								printf("Success1\r\n");
								break;
						case 1:
								OneNet_SendData_slave2();
//								printf("Success2\r\n");
								break;
						case 2:
								OneNet_SendData_limit();
//								printf("SuccessLimit\r\n");
								break;
				}

				which++;
				if (which >= 3) which = 0;   // 0→1→2→0 循环

		}
		
		//订阅消息
		dataPtr = ESP8266_GetIPD(0);//储存平台返回的原始数据
		if(dataPtr != NULL){
			OneNet_RevPro(dataPtr);	
		}
		
		
		
	}
}


