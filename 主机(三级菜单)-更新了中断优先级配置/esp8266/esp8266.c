/**
* ESP8266驱动程序
* 实现与OneNET平台的MQTT通信
*/

//单片机头文件
#include "stm32f10x.h"
#include <stm32f10x_gpio.h>
#include <stm32f10x_rcc.h>
//网络设备驱动
#include "esp8266.h"

//硬件驱动
#include "delay.h"
#include "usart.h"
#include "oled.h"
#include "AT24C02.h"
//C库
#include <string.h>
#include <stdio.h>

//#define ESP8266_WIFI_INFO		"AT+CWJAP=\"Xiaomi_2A5C\",\"999999999\"\r\n"
//#define ESP8266_WIFI_INFO		"AT+CWJAP=\"100Pro\",\"88888888\"\r\n"
#define ESP8266_WIFI_INFO		"AT+CWJAP=\"Redmi_D080\",\"lgq035810wf\"\r\n"
//#define ESP8266_WIFI_INFO		"AT+CWJAP=\"70pro\",\"99999999\"\r\n"

#define ESP8266_ONENET_INFO		"AT+CIPSTART=\"TCP\",\"mqtts.heclouds.com\",1883\r\n"


// 清空ESP8266接收缓存
void ESP8266_Clear(void)
{

	memset(esp8266_RX_BUF, 0, sizeof(esp8266_RX_BUF));
	esp8266_RX_STA = 0;

}

// 等待接收完成
// 返回：REV_OK-接收完成，REV_WAIT-接收超时
_Bool ESP8266_WaitRecive(void)
{
	if(esp8266_RX_STA&0x8000){
		esp8266_RX_STA = 0;
		return REV_OK;
	}
	return REV_WAIT;								//返回接收未完成标志

}

// 发送AT命令并等待响应
// 返回：0-成功，1-失败
_Bool ESP8266_SendCmd(char *cmd, char *res)
{
	unsigned char timeOut = 200;
	
	Usart_SendString(esp8266_uart, (unsigned char *)cmd, strlen((const char *)cmd));
	
	while(timeOut--)
	{
		if(ESP8266_WaitRecive() == REV_OK)							//如果收到数据
		{
			if(strstr((const char *)esp8266_RX_BUF, res) != NULL)		//如果检索到关键词
			{
				ESP8266_Clear();									//清空缓存
				return 0;
			}
		}
		delay_ms(10);
	}
	
	return 1;
}

// 发送数据到服务器
_Bool ESP8266_SendData(unsigned char *data, unsigned short len)
{
    char cmdBuf[32];
    unsigned short wait_ok = 1500;  // 1.5s 等 SEND OK

    sprintf(cmdBuf, "AT+CIPSEND=%d\r\n", len);
    if (ESP8266_SendCmd(cmdBuf, ">")) {      // 等 '>' 失败就返回
        return 0;
    }

    Usart_SendString(esp8266_uart, data, len);

    while (wait_ok--) {
        if (ESP8266_WaitRecive() == REV_OK) {
            if (strstr((const char*)esp8266_RX_BUF, "SEND OK")) return 1;
            if (strstr((const char*)esp8266_RX_BUF, "ERROR"))   return 0;  // 立刻失败
            // 其他回显，清理后继续等
            ESP8266_Clear();
        }
        delay_ms(1);
    }
    return 0; // 超时
}

// 获取平台返回数据
// 格式："+IPD,x:yyy" x为数据长度，yyy为数据内容
unsigned char *ESP8266_GetIPD(unsigned short timeOut)
{
    char *ptrIPD = NULL;
    unsigned short loops = (timeOut==0) ? 1 : timeOut;   // ← 关键

    while (loops--) {
        if (ESP8266_WaitRecive() == REV_OK) {
            ptrIPD = strstr((char*)esp8266_RX_BUF, "IPD,");
            if (ptrIPD) {
                ptrIPD = strchr(ptrIPD, ':');
                return ptrIPD ? (unsigned char*)(ptrIPD+1) : NULL;
            }
        }
        if (timeOut) delay_ms(5);  // 非0才等待
    }
    return NULL;
}
// 初始化ESP8266模块
void ESP8266_Init(void)
{
	
	GPIO_InitTypeDef GPIO_Initure;
	
	RCC_APB2PeriphClockCmd(ESP8266RST_SCK, ENABLE);

	//ESP8266复位引脚
	GPIO_Initure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_Initure.GPIO_Pin = ESP8266RST_PORT;
	GPIO_Initure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(ESP8266RST_GPIO, &GPIO_Initure);
	
	GPIO_WriteBit(ESP8266RST_GPIO, ESP8266RST_PORT, Bit_RESET);
	delay_ms(250);
	GPIO_WriteBit(ESP8266RST_GPIO, ESP8266RST_PORT, Bit_SET);
	delay_ms(500);
	
	ESP8266_Clear();

	OLED_ShowString(0,0,"Wait_esp8266!",16,1);
//	printf("AT\r\n");
	while(ESP8266_SendCmd("AT\r\n", "OK"))
		delay_ms(500);	

//	printf("AT+CWMODE=1\r\n");
	while(ESP8266_SendCmd("AT+CWMODE=1\r\n", "OK"))
		delay_ms(500);
	
//	printf("AT+CWDHCP=1,1\r\n");
	while(ESP8266_SendCmd("AT+CWDHCP=1,1\r\n", "OK"))
		delay_ms(500);
	
//	printf("%s\r\n",ESP8266_WIFI_INFO);
	while(ESP8266_SendCmd(ESP8266_WIFI_INFO, "GOT IP"))
		delay_ms(500);
	
//	printf("%s\r\n",ESP8266_ONENET_INFO);
	while(ESP8266_SendCmd(ESP8266_ONENET_INFO, "CONNECT"))
		delay_ms(500);
	
	OLED_Clear();
	OLED_ShowString(0,0,"esp8266_OK!",16,1);

//	printf("ESP8266 Init OK\r\n");
	
	delay_ms(500);


}
