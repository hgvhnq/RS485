/****************************************************************************************************************
@文件名称:KEY.C
@功能说明:初始化硬件按键对应的GPIO模式
@版    本:V1.0.0
@接口说明:  
@修改日志:
****************************************************************************************************************/
#include "key.h"
#include "delay.h"


/***************************************************************************************************************
@函数名称:按键端口初始化函数
@入口参数:无
@出口参数:无
@功能说明:初始化硬件连接的GPIO模式 
***************************************************************************************************************/
void KeyInit(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(KEY_RCC ,ENABLE);								//使能端口时钟
	
	GPIO_InitStructure.GPIO_Pin = KEY_dowm_Pin | KEY_up_Pin | KEY_back_Pin | KEY_enter_Pin;			//端口配置
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;							//上拉输入
	GPIO_Init(KEY_PORT,&GPIO_InitStructure);								//初始化GPIO为上拉输入功能
}
/***************************************************************************************************************
@函数名称:按键扫描函数
@入口参数:mode    1可重复进入即连按模式  0不可连按
@出口参数:u8型 按键值   
@功能说明:按键扫描，返回一个值 用来识别是那一个按键按下
***************************************************************************************************************/
u8 KeyScan(unsigned char ucMode)
{
    static u8 key_released = 1;      // 1=全松手，0=已有按下未释放
		u8 e,b,u,d;
    if(ucMode) key_released = 1;     // 连按模式允许重复触发

    // 按下为低电平
    e = !GPIO_ReadInputDataBit(KEY_PORT, KEY_enter_Pin);
    b = !GPIO_ReadInputDataBit(KEY_PORT, KEY_back_Pin);
    u = !GPIO_ReadInputDataBit(KEY_PORT, KEY_up_Pin);
    d = !GPIO_ReadInputDataBit(KEY_PORT, KEY_dowm_Pin);

    if(key_released && (e || b || u || d))
    {
        delay_ms(10);  // 消抖
        key_released = 0;

        if(!GPIO_ReadInputDataBit(KEY_PORT, KEY_enter_Pin)) return PRES_enter;
        if(!GPIO_ReadInputDataBit(KEY_PORT, KEY_back_Pin))  return PRES_back;
        if(!GPIO_ReadInputDataBit(KEY_PORT, KEY_up_Pin))    return PRES_up;
        if(!GPIO_ReadInputDataBit(KEY_PORT, KEY_dowm_Pin))  return PRES_down;
    }

    if(GPIO_ReadInputDataBit(KEY_PORT, KEY_enter_Pin) &&
       GPIO_ReadInputDataBit(KEY_PORT, KEY_back_Pin)  &&
       GPIO_ReadInputDataBit(KEY_PORT, KEY_up_Pin)    &&
       GPIO_ReadInputDataBit(KEY_PORT, KEY_dowm_Pin))
    {
        key_released = 1; // 全部松手
    }

    return 0;
}






