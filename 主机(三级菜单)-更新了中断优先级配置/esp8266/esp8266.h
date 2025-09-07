#ifndef _ESP8266_H_
#define _ESP8266_H_



#define ESP8266RST_PORT GPIO_Pin_1
#define ESP8266RST_GPIO GPIOB
#define ESP8266RST_SCK RCC_APB2Periph_GPIOB

#define REV_OK		0	//接收完成标志
#define REV_WAIT	1	//接收未完成标志
// esp8266 使用的是串口三
//尽量使用sendstring
#define esp8266_printf u3_printf  
#define esp8266_RX_STA USART3_RX_STA
#define esp8266_RX_BUF USART3_RX_BUF
#define esp8266_uart  USART3
void ESP8266_Init(void);

void ESP8266_Clear(void);
_Bool ESP8266_SendData(unsigned char *data, unsigned short len);


unsigned char *ESP8266_GetIPD(unsigned short timeOut);

#endif

