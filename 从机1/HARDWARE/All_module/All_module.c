#include "All_module.h"


extern unsigned char data[64];//用于存放读取的传感器数据

uint16_t light;//光照强度
uint16_t soil_humi;//土壤湿度
float soil_temp;//土壤温度
uint16_t co2;//二氧化碳浓度
DHT11_Data_TypeDef DHT11_Data;//空气温湿度

extern uint8_t BUMP_state;//水泵开关状态

extern uint8_t FAN_state;//风扇开关状态

extern uint8_t LED3_state;//灯泡开关状态


void Sensor_Init(void)
{
		LED_Init();		  								//初始化LED
	
		LDR_Init();											//初始化光敏模块

		TS_Init();//初始化土壤湿度模块

	
		DS18B20_Init();//初始化土壤温度模块
	
		USART3_Config_CO2_init();									//初始化CO2模块
//	CO2GetData(&co2);
//	printf("二氧化碳浓度: %dppm\r\n",co2);
//	sprintf((char*)buff,"%dppm  ",co2);
//	OLED_ShowString(50,30,buff,16,1);


		BUMP_Init();																//初始化水泵模块
//	BUMP_ON;
//	delay_ms(1000);
//	delay_ms(1000);
//	delay_ms(1000);
//	delay_ms(1000);
//	delay_ms(1000);//开，然后关掉
//	BUMP_OFF;

		FAN_Init();//风扇

//		Read_DHT11(&DHT11_Data);						//DHT11模块（在此函数内部已初始化）
//		DHT11_Data.temp	= DHT11_GetTemperature(&DHT11_Data);
//		printf("空气温度: %.1f℃\r\n",DHT11_Data.temp);
//		printf("空气湿度: %d%%\r\n",DHT11_Data.humi_int);
//		

	
}

/**
 * @brief 将各传感器数据按顺序存入data数组
 * 存储顺序：光照强度 -> 土壤湿度 -> 土壤温度 -> 二氧化碳浓度 -> 
 *          DHT11湿度整数部分 -> DHT11温度值 -> 水泵状态
 *	采用顺序存储方式，每个数据按照其类型的字节长度拆分后存入数组
 *	对于多字节数据（uint16_t、float），按内存字节顺序存储（低地址字节在前）
 */

//光照强度: 244 lx
//土壤湿度: 10%
//土壤温度: 26.3℃
//二氧化碳浓度: 0 ppm
//空气温度: 25.4℃
//空气湿度: 51%
//水泵状态: 关闭
//风扇状态: 关闭
//灯泡状态: 关闭



void SensorData(void)
{
    uint16_t temp_val;
    uint8_t index = 0;

    // 获取最新数据
    light = LDR_LuxData();
    soil_humi = TS_GetData();
    soil_temp = DS18B20_Get_Temp();
    CO2GetData(&co2);
    Read_DHT11(&DHT11_Data);
    DHT11_Data.temp = DHT11_GetTemperature(&DHT11_Data);

    // 1. 光照强度（寄存器0x0000）
    data[index++] = (light >> 8) & 0xFF;
    data[index++] = light & 0xFF;

    // 2. 土壤湿度（寄存器0x0001）
    data[index++] = (soil_humi >> 8) & 0xFF;
    data[index++] = soil_humi & 0xFF;

    // 3. 土壤温度（寄存器0x0002，float→uint16）
    temp_val = (uint16_t)(soil_temp);
    data[index++] = (temp_val >> 8) & 0xFF;
    data[index++] = temp_val & 0xFF;


    // 4. 二氧化碳浓度（寄存器0x0003）
    data[index++] = (co2 >> 8) & 0xFF;
    data[index++] = co2 & 0xFF;

    // 5. 空气温度（寄存器0x0004，float→uint16，放大10倍）
    temp_val = (uint16_t)(DHT11_Data.temp * 10);
    data[index++] = (temp_val >> 8) & 0xFF;
    data[index++] = temp_val & 0xFF;

    // 6. 空气湿度（寄存器0x0005）
    data[index++] = 0x00;  // DHT11 的湿度整数部分足够用一个字节，高位补 0
    data[index++] = DHT11_Data.humi_int;

    // 7. 水泵状态（寄存器0x0006）
    data[index++] = 0x00;
    data[index++] = BUMP_state;

    // 8. 风扇状态（寄存器0x0007）
    data[index++] = 0x00;
    data[index++] = FAN_state;
		
		// 9. 灯泡状态（寄存器0x0008）
    data[index++] = 0x00;
    data[index++] = LED3_state;
		

    // 填充剩余空间
    while (index < 64)
        data[index++] = 0x00;
}
void PrintSensorData_temp(void)
{
		uint8_t i = 0;
    printf("Sensor Data (Hex):\r\n");
    for (i = 0; i < 64; i++)
    {
        printf("%02X ", data[i]);
        if ((i + 1) % 16 == 0)
            printf("\r\n");  // 每行打印16个字节
    }
}
void printSensorData(void)//仅作为串口1打印调试用
{
//		light = LDR_LuxData();
//		soil_humi = TS_GetData();
//		soil_temp = DS18B20_Get_Temp();
//		CO2GetData(&co2);
//		Read_DHT11(&DHT11_Data);						//DHT11模块（在此函数内部已初始化）
//		DHT11_Data.temp	= DHT11_GetTemperature(&DHT11_Data);
	
	
    // 光照强度（单位：勒克斯 lx）
    printf("光照强度: %d lx\r\n", light);
    
    // 土壤湿度（单位：%）
    printf("土壤湿度: %d%%\r\n", soil_humi);
    
    // 土壤温度（单位：℃，保留1位小数）
    printf("土壤温度: %4.1f℃\r\n", (float)soil_temp/10);
    
    // 二氧化碳浓度（单位：ppm）
    printf("二氧化碳浓度: %d ppm\r\n", co2);
    
    // 空气温度（示例格式）
    printf("空气温度: %.1f℃\r\n", DHT11_Data.temp);
    
    // 空气湿度（示例格式）
    printf("空气湿度: %d%%\r\n", DHT11_Data.humi_int);
    
    // 水泵状态（根据状态值打印文字描述）
    printf("水泵状态: %s\r\n", BUMP_state ? "开启" : "关闭");
		    
    // 风扇状态（根据状态值打印文字描述）
    printf("风扇状态: %s\r\n", FAN_state ? "开启" : "关闭");
		
		// 灯泡状态（根据状态值打印文字描述）
    printf("灯泡状态: %s\r\n", LED3_state ? "开启" : "关闭");
		
		printf("\r\n");
		printf("\r\n");
		
//		delay_ms(500);
}
