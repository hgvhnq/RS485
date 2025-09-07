
/* 头文件 */
#include "demo.h"
#include "rs485.h"
#include "usart.h"
#include "led.h"	
#include "All_module.h"
extern uint8_t BUMP_state;//水泵开关状态

extern uint8_t FAN_state;//风扇开关状态

extern uint8_t LED3_state;//灯泡开关状态


/****************************************************************************************************
 * 函数名称： void TestOpr(void)
 * 入口参数：无
 * 返回  值：无
 * 功能说明：通过识别主机发送的报文的数据来执行想要设计的功能实现
 *			 例：主机发送的报文是写命令 寄存器组为01 数据为0x55 则寄存器组 regGroup[1] = 0x55
 *				 可在函数里使用这个值为进行对应操作
 *
 *			 例：如果主机发送的报文是读命令，那么在RS485.C=>UartDriver函数里会返回对应寄存器组的数据
 *				 寄存器组的数据是从机状态和数据的体现，在从机里随工作的变化而更新即可实现
 ***************************************************************************************************/
void TestOpr(void)
{	
	if (ReadDateVal[1] == 0x01)
	{
//		printf("开水泵\r\n");
		BUMP_ON;
		BUMP_state = 1;
		ReadDateVal[1] = 0;				//这里是为了防止重复输出
	}
	else if(ReadDateVal[1] == 0x02)
	{
//		printf("关水泵\r\n");
		BUMP_OFF;
		BUMP_state = 0;
		ReadDateVal[1] = 0;				//这里是为了防止重复输出
	}
	
	
	
	if(ReadDateVal[2] == 0x01)
	{
//		printf("开风扇\r\n");
		FAN_ON;
		FAN_state = 1;
		ReadDateVal[2] = 0;				//这里是为了防止重复输出
	}
	else if(ReadDateVal[2] == 0x02)
	{
//		printf("关风扇\r\n");
		FAN_OFF;
		FAN_state = 0;
		ReadDateVal[2] = 0;				//这里是为了防止重复输出
	}
	
	
	
	if(ReadDateVal[3] == 0x01)
	{
//		printf("开灯\r\n");
		LED3 = 1;
		LED3_state = 1;
		ReadDateVal[3] = 0;				//这里是为了防止重复输出
	}
	else if(ReadDateVal[3] == 0x02)
	{
//		printf("关灯\r\n");
		LED3 = 0;
		LED3_state = 0;
		ReadDateVal[3] = 0;				//这里是为了防止重复输出
	}
}


/* END */
