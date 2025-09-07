
#include "dht11.h"
#include "stm32f10x.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "delay.h"


// 初始化DHT11引脚为输出模式
void DHT11_GPIO_Config(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(DHT11_CLK, ENABLE); 
														   
  GPIO_InitStructure.GPIO_Pin = DHT11_PIN;	
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
  GPIO_Init(DHT11_PORT, &GPIO_InitStructure);

	GPIO_SetBits(DHT11_PORT, DHT11_PIN);	 
}

// 配置DHT11引脚为上拉输入
static void DHT11_Mode_IPU(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
	
	GPIO_InitStructure.GPIO_Pin = DHT11_PIN;
GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

// 配置DHT11引脚为推挽输出
static void DHT11_Mode_Out_PP(void)
{
 	GPIO_InitTypeDef GPIO_InitStructure;
															   
  GPIO_InitStructure.GPIO_Pin = DHT11_PIN;	
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

// 从DHT11读取一个字节(MSB先行)
static uint8_t Read_Byte(void) 
{
	uint8_t i, temp=0;

	for(i=0;i<8;i++)    
	{	   
while(DHT11_DATA_IN()==Bit_RESET);  // 等待50us低电平结束

// 高电平持续时间: 23~27us表示0, 68~74us表示1
delay_us(40);

if(DHT11_DATA_IN()==Bit_SET)
{
while(DHT11_DATA_IN()==Bit_SET);
temp|=(uint8_t)(0x01<<(7-i));  // MSB先行
}
else
{   
temp&=(uint8_t)~(0x01<<(7-i));
}
	}
	return temp;
}

// 读取DHT11完整数据(40bit)
// 返回：成功-SUCCESS，失败-ERROR
uint8_t Read_DHT11(DHT11_Data_TypeDef *DHT11_Data)
{  	
DHT11_Mode_Out_PP();   // 设置为输出

// 起始信号
DHT11_DATA_OUT(LOW);   // 主机拉低(至少18ms)
delay_ms(18);       

DHT11_DATA_OUT(HIGH);  // 主机拉高(20-40us)
delay_us(30);        

// 等待DHT11响应
DHT11_Mode_IPU();   
   
if(DHT11_DATA_IN()==Bit_RESET)  // 检测DHT11响应
{  
while(DHT11_DATA_IN()==Bit_RESET);  // 等待80us低电平结束
while(DHT11_DATA_IN()==Bit_SET);    // 等待80us高电平结束

// 接收数据
		DHT11_Data->humi_int= Read_Byte();
		DHT11_Data->humi_deci= Read_Byte();
		DHT11_Data->temp_int= Read_Byte();
		DHT11_Data->temp_deci= Read_Byte();
		DHT11_Data->check_sum= Read_Byte();

DHT11_Mode_Out_PP();    // 恢复为输出模式
DHT11_DATA_OUT(HIGH);   // 总线拉高

// 检查校验和
		if(DHT11_Data->check_sum == DHT11_Data->humi_int + DHT11_Data->humi_deci + DHT11_Data->temp_int+ DHT11_Data->temp_deci)
			return SUCCESS;
		else 
			return ERROR;
	}
	else
	{		
		return ERROR;
	}   
}

// 将温度的整数和小数部分合成float
float DHT11_GetTemperature(DHT11_Data_TypeDef *data)
{
    // 整数部分 + 小数部分/10（转换为float）
    return (float)data->temp_int + (float)data->temp_deci / 10.0f;
}
