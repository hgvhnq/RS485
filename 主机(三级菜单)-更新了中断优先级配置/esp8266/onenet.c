/**
	************************************************************
	************************************************************
	************************************************************
	*	文件名： 	onenet.c
	*
	*	作者： 		小光学嵌入式
	*
	*	日期： 		2024-04-10
	*
	*	版本： 		V1.1
	*
	*	说明： 		与onenet平台的数据交互接口层
	*
	*	修改记录：	V1.0：协议封装、返回判断都在同一个文件，并且不同协议接口不同。
	*				V1.1：提供统一接口供应用层使用，根据不同协议文件来封装协议相关的内容。
	************************************************************
	************************************************************
	************************************************************
**/

//网络设备
#include "esp8266.h"

//协议文件
#include "onenet.h"
#include "mqttkit.h"

//硬件驱动


#include "usart.h"

#include "delay.h"
#include "oled.h"


#include "demo.h"
#include "menu.h"
#include "AT24C02.h"

//C库
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

//json库
#include"cjson.h"



#define PROID		"qrI98Kqaa6"  //产品ID

#define AUTH_INFO	"version=2018-10-31&res=products%2FqrI98Kqaa6%2Fdevices%2Fhost&et=1817825262&method=md5&sign=%2B%2BxubWkH323D9qw6QlXcsQ%3D%3D"  //鉴权信息

#define DEVID		"host"   //设备名称

//PY7xxfj/yCiDe9Dp51iXqB1fxZjYYlbpeXs/2Pe5u409ENRegGyMU8CPFWcM6MbL


 



// === 写命令的“待执行”标志（-1=无待执行，0=关，1=开） ===
volatile int8_t led1_pending = -1;
volatile int8_t led2_pending = -1;
volatile int8_t bump1_pending = -1;
volatile int8_t bump2_pending = -1;
volatile int8_t fan1_pending = -1;
volatile int8_t fan2_pending = -1;

extern u16 ReadDateVal_slave1[64];//用于存放读取的传感器数据
extern u16 ReadDateVal_slave2[64];


//数据阈值
extern uint16_t light_high;
extern uint16_t light_low;

extern uint16_t soilHumi_high;
extern uint16_t soilHumi_low;

extern uint16_t co2_high;
extern uint16_t co2_low;

extern float airTemp_high;
extern float airTemp_low;

extern uint16_t airHumi_high;
extern uint16_t airHumi_low;

//模式设置
extern u8 auto_slave;




// —— 投递API：仅设置闩锁，由调度器在 WRITE_* 阶段真正发帧 ——
void RS485_PostLedCmd (uint8_t slave, uint8_t on){
    if (slave == 0x01) led1_pending  = on ? 1 : 0;
    else if (slave == 0x02) led2_pending = on ? 1 : 0;
}
void RS485_PostBumpCmd(uint8_t slave, uint8_t on){
    if (slave == 0x01) bump1_pending = on ? 1 : 0;
    else if (slave == 0x02) bump2_pending = on ? 1 : 0;
}
void RS485_PostFanCmd (uint8_t slave, uint8_t on){
    if (slave == 0x01) fan1_pending  = on ? 1 : 0;
    else if (slave == 0x02) fan2_pending  = on ? 1 : 0;
}

//==========================================================
//	函数名称：	OneNet_DevLink
//
//	函数功能：	与onenet创建连接
//
//	入口参数：	无
//
//	返回参数：	0-成功	1-失败
//
//	说明：		与onenet平台建立连接
//==========================================================
_Bool OneNet_DevLink(void)
{
	
	MQTT_PACKET_STRUCTURE mqttPacket = {NULL, 0, 0, 0};					//协议包

	unsigned char *dataPtr;
	
	_Bool status = 1;

	if(MQTT_PacketConnect(PROID, AUTH_INFO, DEVID, 256, 1, MQTT_QOS_LEVEL0, NULL, NULL, 0, &mqttPacket) == 0) //修改clean_session=1
	{
		ESP8266_SendData(mqttPacket._data, mqttPacket._len);			//上传平台
		
		dataPtr = ESP8266_GetIPD(250);									//等待平台响应
		if(dataPtr != NULL)//如果平台返回数据不为空则
		{
			if(MQTT_UnPacketRecv(dataPtr) == MQTT_PKT_CONNACK)//	MQTT数据接收类型判断（connack报文）
			{
				switch(MQTT_UnPacketConnectAck(dataPtr))//打印是否连接成功及连接失败的原因
				{
					case 0:
//							printf( "Tips:	连接成功\r\n");
							OLED_ShowString(0,16,"onenet_OK!",16,1);
							status = 0;
							delay_ms(300);
							OLED_Clear();
							UI_MenuEnter();        //清屏后马上把页面1画出来
							break;
					
					case 1:		
							printf(  "WARN:	连接失败：协议错误\r\n");
							break;
					case 2:
									
							printf(  "WARN:	连接失败：非法的clientid\r\n");
							break;
					case 3:
							printf(  "WARN:	连接失败：服务器失败\r\n");
							break;
					case 4:
							printf(  "WARN:	连接失败：用户名或密码错误\r\n");
							break;
					case 5:
							printf(  "WARN:	连接失败：非法链接(比如token非法)\r\n");
							break;
					
					default:
							printf(  "ERR:	连接失败：未知错误\r\n");
							break;
				}
			}
		}
		
		MQTT_DeleteBuffer(&mqttPacket);								//删包
	}
	else{
		printf( "WARN:	MQTT_PacketConnect Failed\r\n");
	}
	delay_ms(500);
	return status;
	
}

uint16_t OneNet_FillBuf_slave1(char *buf)
{
		char text[48];

    strcpy(buf, "{\"id\":\"123\",\"params\":{");

    memset(text, 0, sizeof(text));
    sprintf(text, "\"light_slave1\":{\"value\":%d},", ReadDateVal_slave1[0]);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"soil_humi_slave1\":{\"value\":%d},", ReadDateVal_slave1[1]);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"soil_temp_slave1\":{\"value\":%.1f},", ReadDateVal_slave1[2] / 10.0f);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"co2_slave1\":{\"value\":%d},", ReadDateVal_slave1[3]);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"air_temp_slave1\":{\"value\":%.1f},", ReadDateVal_slave1[4] / 10.0f);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"air_humi_slave1\":{\"value\":%d},", ReadDateVal_slave1[5]);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"bump_slave1\":{\"value\":%s},", ReadDateVal_slave1[6] ? "true" : "false");
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"fan_slave1\":{\"value\":%s},", ReadDateVal_slave1[7] ? "true" : "false");
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"led_slave1\":{\"value\":%s}", ReadDateVal_slave1[8] ? "true" : "false");  // 最后一个不加逗号
    strcat(buf, text);

    strcat(buf, "}}");

    return strlen(buf);
}


//==========================================================
//	函数名称：	OneNet_SendData
//
//	函数功能：	上传数据到平台
//
//	入口参数：	type：发送数据的格式
//
//	返回参数：	无
//
//	说明：		
//==========================================================
void OneNet_SendData_slave1(void)
{
	
	MQTT_PACKET_STRUCTURE mqttPacket = {NULL, 0, 0, 0};												//协议包
	
	char buf[512];
	
	short body_len = 0, i = 0;
	memset(buf, 0, sizeof(buf));//清空数组内容
	
	body_len = OneNet_FillBuf_slave1(buf);	//获取当前需要发送的数据流的总长度
//	printf("%s\r\n",buf);
	if(body_len)
	{
		if(MQTT_PacketSaveData(DEVID, body_len, NULL, 5, &mqttPacket) == 0)
		{
			for(; i<body_len; i++) mqttPacket._data[mqttPacket._len++] = buf[i];
			if (!ESP8266_SendData(mqttPacket._data, mqttPacket._len)) {
					MQTT_DeleteBuffer(&mqttPacket);
					return; // 发送失败就别再往下拖
    }
			MQTT_DeleteBuffer(&mqttPacket);
			
		}

		else;
//			printf(  "WARN:EDP_NewBuffer Failed\r\n");
	}
}

uint16_t OneNet_FillBuf_slave2(char *buf)
{
		char text[48];

		strcpy(buf, "{\"id\":\"123\",\"params\":{");

		memset(text, 0, sizeof(text));
		sprintf(text, "\"light_slave2\":{\"value\":%d},", ReadDateVal_slave2[0]);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"soil_humi_slave2\":{\"value\":%d},", ReadDateVal_slave2[1]);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"soil_temp_slave2\":{\"value\":%.1f},", ReadDateVal_slave2[2] / 10.0f);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"co2_slave2\":{\"value\":%d},", ReadDateVal_slave2[3]);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"air_temp_slave2\":{\"value\":%.1f},", ReadDateVal_slave2[4] / 10.0f);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"air_humi_slave2\":{\"value\":%d},", ReadDateVal_slave2[5]);
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"bump_slave2\":{\"value\":%s},", ReadDateVal_slave2[6] ? "true" : "false");
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"fan_slave2\":{\"value\":%s},", ReadDateVal_slave2[7] ? "true" : "false");
		strcat(buf, text);

		memset(text, 0, sizeof(text));
		sprintf(text, "\"led_slave2\":{\"value\":%s}", ReadDateVal_slave2[8] ? "true" : "false");  // 最后一个不加逗号
		strcat(buf, text);

		strcat(buf, "}}");

		return strlen(buf);
}

//{
//  "id": "123",
//  "params": {
//    "light_slave2": {
//      "value": 0
//    },
//    "soil_humi_slave2": {
//      "value": 0
//    },
//    "soil_temp_slave2": {
//      "value": 0.0
//    },
//    "co2_slave2": {
//      "value": 0
//    },
//    "air_temp_slave2": {
//      "value": 0.0
//    },
//    "air_humi_slave2": {
//      "value": 0
//    },
//    "bump_slave2": {
//      "value": false
//    },
//    "fan_slave2": {
//      "value": false
//    },
//    "led_slave2": {
//      "value": false
//    }
//  }
//}
void OneNet_SendData_slave2(void)
{
	
	MQTT_PACKET_STRUCTURE mqttPacket = {NULL, 0, 0, 0};												//协议包
	
	char buf[512];
	
	short body_len = 0, i = 0;
	memset(buf, 0, sizeof(buf));//清空数组内容
	
	body_len = OneNet_FillBuf_slave2(buf);	//获取当前需要发送的数据流的总长度
//	printf("%s\r\n",buf);
	if(body_len)
	{
		if(MQTT_PacketSaveData(DEVID, body_len, NULL, 5, &mqttPacket) == 0)							//封包
		{
			for(; i < body_len; i++){
				mqttPacket._data[mqttPacket._len++] = buf[i];
			}
			ESP8266_SendData(mqttPacket._data, mqttPacket._len);									//上传数据到平台
			MQTT_DeleteBuffer(&mqttPacket);															//删包
			
			
		}
		else;
//			printf(  "WARN:EDP_NewBuffer Failed\r\n");
	}
	
}


uint16_t OneNet_FillBuf_limit(char *buf)
{
		char text[48];
	    /* 一次性取 EEP 值 */
    u16 e_light_high     = EE_ReadU16(EE_ADDR_LIGHT_H);
    u16 e_light_low      = EE_ReadU16(EE_ADDR_LIGHT_L);
    u16 e_soilHumi_high  = EE_ReadU16(EE_ADDR_SOILHUMI_H);
    u16 e_soilHumi_low   = EE_ReadU16(EE_ADDR_SOILHUMI_L);
    u16 e_co2_high       = EE_ReadU16(EE_ADDR_CO2_H);
    u16 e_co2_low        = EE_ReadU16(EE_ADDR_CO2_L);
		float e_airtemp_high = (float)EE_ReadU16(EE_ADDR_AIRTEMP_H_T) / 10.0f;
		float e_airtemp_low  = (float)EE_ReadU16(EE_ADDR_AIRTEMP_L_T) / 10.0f;
    u16 e_airhumi_high   = EE_ReadU16(EE_ADDR_AIRHUMI_H);
    u16 e_airhumi_low    = EE_ReadU16(EE_ADDR_AIRHUMI_L);
    u8  e_auto           = AT24CXX_ReadOneByte(EE_ADDR_AUTO_SLAVE) ? 1 : 0;

    strcpy(buf, "{\"id\":\"123\",\"params\":{");

    memset(text, 0, sizeof(text));
    sprintf(text, "\"light_high\":{\"value\":%d},",e_light_high);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"light_low\":{\"value\":%d},",e_light_low);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"soilHumi_high\":{\"value\":%d},",e_soilHumi_high);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"soilHumi_low\":{\"value\":%d},",e_soilHumi_low);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"co2_high\":{\"value\":%d},",e_co2_high);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"co2_low\":{\"value\":%d},",e_co2_low);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"airTemp_high\":{\"value\":%.1f},",e_airtemp_high);
    strcat(buf, text);

    memset(text, 0, sizeof(text));
    sprintf(text, "\"airTemp_low\":{\"value\":%.1f},",e_airtemp_low);
    strcat(buf, text);

		memset(text, 0, sizeof(text));
    sprintf(text, "\"airHumi_high\":{\"value\":%d},",e_airhumi_high);
    strcat(buf, text);
		
    memset(text, 0, sizeof(text));
    sprintf(text, "\"airHumi_low\":{\"value\":%d},",e_airhumi_low); 
    strcat(buf, text);
		
		memset(text, 0, sizeof(text));
    sprintf(text, "\"auto_slave\":{\"value\":%d}",e_auto);  // 最后一个不加逗号
    strcat(buf, text);

    strcat(buf, "}}");

    return strlen(buf);
}

void OneNet_SendData_limit(void)
{
		MQTT_PACKET_STRUCTURE mqttPacket = {NULL, 0, 0, 0};												//协议包
		
		char buf[512];
		
		short body_len = 0, i = 0;
		memset(buf, 0, sizeof(buf));//清空数组内容
		
		body_len = OneNet_FillBuf_limit(buf);	//获取当前需要发送的数据流的总长度
//		printf("%s\r\n",buf);
		if(body_len)
		{
			if(MQTT_PacketSaveData(DEVID, body_len, NULL, 5, &mqttPacket) == 0)
			{
				for(; i<body_len; i++) mqttPacket._data[mqttPacket._len++] = buf[i];
				if (!ESP8266_SendData(mqttPacket._data, mqttPacket._len)) {
						MQTT_DeleteBuffer(&mqttPacket);
						return; // 发送失败就别再往下拖
			}
				MQTT_DeleteBuffer(&mqttPacket);
				
			}

			else;
	//			printf(  "WARN:EDP_NewBuffer Failed\r\n");
		}
}
//==========================================================
//	函数名称：	OneNET_Publish
//
//	函数功能：	发布消息
//
//	入口参数：	topic：发布的主题
//				msg：消息内容
//
//	返回参数：	无
//
//	说明：		
//==========================================================
void OneNET_Publish(const char *topic, const char *msg)
{

	MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0, 0, 0};						//协议包
	
	//UsartPrintf(USART_DEBUG, "Publish Topic: %s, Msg: %s\r\n", topic, msg);
	
	if(MQTT_PacketPublish(MQTT_PUBLISH_ID, topic, msg, strlen(msg), MQTT_QOS_LEVEL0, 0, 1, &mqtt_packet) == 0)
	{
		ESP8266_SendData(mqtt_packet._data, mqtt_packet._len);					//向平台发送订阅请求
		
		MQTT_DeleteBuffer(&mqtt_packet);										//删包
	}

}


//==========================================================
//	函数名称：	OneNET_Subscribe
//
//	函数功能：	订阅
//
//	入口参数：	无
//
//	返回参数：	无
//
//	说明：		
//==========================================================
void OneNET_Subscribe(void)
{
	
	MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0, 0, 0};						//协议包
	
	char topic_buf[56];
	const char *topic = topic_buf;
	
	snprintf(topic_buf, sizeof(topic_buf), "$sys/%s/%s/thing/property/set", PROID, DEVID);
	
	//UsartPrintf(USART_DEBUG, "Subscribe Topic: %s\r\n", topic_buf);
	
	if(MQTT_PacketSubscribe(MQTT_SUBSCRIBE_ID, MQTT_QOS_LEVEL0, &topic, 1, &mqtt_packet) == 0)
	{
		ESP8266_SendData(mqtt_packet._data, mqtt_packet._len);					//向平台发送订阅请求
		
		MQTT_DeleteBuffer(&mqtt_packet);										//删包
	}

}



//==========================================================
//	函数名称：	OneNet_RevPro
//
//	函数功能：	平台返回数据检测
//
//	入口参数：	dataPtr：平台返回的数据
//
//	返回参数：	无
//
//	说明:
/* ============================================================
 * JSON 指令解析（零动态内存，不用 cJSON）
 * 一次性支持多开关：led/bump/fan 的 slave1/2
 * 以及阈值：light/soilhumi/co2/airtemp/airhumi、auto_slave
 * 关键策略：在原始 payload 字节流中有界扫描键名，向后找 ':'，跳过空白/引号/反斜杠，再读值
 * 注意：QoS=0 的 PUBLISH 不回 set_reply，避免接收阶段发数据导致掉线。
																					避免接收阶段发数据导致掉线。
																					避免接收阶段发数据导致掉线。
																					避免接收阶段发数据导致掉线。
//						             ===原因推测：下面这个if导致掉线 ===
//             SDK会用 cmdid_topic + req_payload 自动生成 set_reply（含相同id） 
//            if (MQTT_PacketCmdResp(cmdid_topic, req_payload, &mqtt_packet) == 0)
//            {
////                printf("Tips: Send set_reply\r\n");
//                ESP8266_SendData(mqtt_packet._data, mqtt_packet._len);
//                MQTT_DeleteBuffer(&mqtt_packet);
//            }
============================================================ */

/* --- 有界扫描：在 [buf,len) 里找键名后面的 ':'，返回值起始指针 p（跳过空白、引号、反斜杠） --- */
static int find_value_start(const char *buf, unsigned int len,
                            const char *key, const char **out_p)
{
    unsigned int i, j, klen;
    const char *p;

    if (!buf || !key || !out_p) return 0;
    *out_p = NULL;
    klen = (unsigned int)strlen(key);
    if (klen == 0 || len < klen + 2) return 0;

    for (i = 0; i + klen < len; i++) {
        if (buf[i] == key[0] && i + klen <= len && memcmp(buf + i, key, klen) == 0) {
            /* 从 key 后最多 128 字节内找 ':' */
            p = buf + i + klen;
            for (j = 0; j < 128 && (p + j) < (buf + len); j++) {
                if (p[j] == ':') { p = p + j + 1; break; }
            }
            if (j >= 128 || p >= buf + len) continue;

            /* 跳过空白/引号/反斜杠（兼容 message 内的转义 JSON） */
            while (p < buf + len &&
                  (*p==' ' || *p=='\t' || *p=='\r' || *p=='\n' || *p=='\\' || *p=='\"')) {
                p++;
            }
            if (p >= buf + len) return 0;

            *out_p = p;
            return 1;
        }
    }
    return 0;
}

/* --- 解析布尔 true/false 或 0/1 为 out_val(0/1) --- */
static int parse_bool_token(const char *p, const char *end, int *out_val)
{
    if (!p || !out_val) return 0;
    *out_val = -1;

    if (end - p >= 4 && p[0]=='t' && p[1]=='r' && p[2]=='u' && p[3]=='e') { *out_val = 1; return 1; }
    if (end - p >= 5 && p[0]=='f' && p[1]=='a' && p[2]=='l' && p[3]=='s' && p[4]=='e') { *out_val = 0; return 1; }
    if (p[0]=='1' || (p[0]=='+' && (p+1)<end && p[1]=='1')) { *out_val = 1; return 1; }
    if (p[0]=='0' || (p[0]=='+' && (p+1)<end && p[1]=='0')) { *out_val = 0; return 1; }

    return 0;
}

/* --- 解析无符号整型（阈值用），返回 out_u16 --- */
static int parse_u16_token(const char *p, const char *end, unsigned short *out_u16)
{
    unsigned long acc = 0;
    int any = 0;

    if (!p || !out_u16) return 0;
    /* 跳可能的 '+' 号 */
    if (p < end && (*p == '+')) p++;

    while (p < end && *p >= '0' && *p <= '9') {
        acc = acc * 10 + (unsigned long)(*p - '0');
        if (acc > 65535UL) acc = 65535UL;
        p++; any = 1;
    }
    if (!any) return 0;
    *out_u16 = (unsigned short)acc;
    return 1;
}

/* --- 解析浮点（仅支持简单形式：[-+]ddd(.ddd)?），返回 x10 四舍五入后的 u16 --- */
static int parse_float_x10_token(const char *p, const char *end, unsigned short *out_u16)
{
    int sign = 1;
    unsigned long int_part = 0;
    unsigned long frac_part = 0;
    unsigned long frac_scale = 1;
    int has_digit = 0;

    if (!p || !out_u16) return 0;

    if (*p == '+') { p++; }
    else if (*p == '-') { sign = -1; p++; }

    /* 整数部分 */
    while (p < end && *p >= '0' && *p <= '9') {
        int_part = int_part * 10 + (unsigned long)(*p - '0');
        has_digit = 1;
        p++;
    }
    /* 小数部分（可选） */
    if (p < end && *p == '.') {
        p++;
        while (p < end && *p >= '0' && *p <= '9') {
            frac_part = frac_part * 10 + (unsigned long)(*p - '0');
            frac_scale *= 10;
            has_digit = 1;
            p++;
        }
    }
    if (!has_digit) return 0;

    /* 计算 x10 四舍五入：x10 = int_part*10 + round(frac*10/scale) */
    /* 先算 (frac_part * 10 + scale/2) / scale 实现四舍五入 */
    {
        unsigned long num = frac_part * 10UL + (frac_scale / 2UL);
        unsigned long frac_x10 = (frac_scale ? (num / frac_scale) : 0UL);
        long total = (long)(int_part * 10UL + frac_x10);
        if (sign < 0) total = -total;
        if (total < 0) total = 0; /* 阈值不用负数，钳到 0 */
        if (total > 65535) total = 65535;
        *out_u16 = (unsigned short)total;
        return 1;
    }
}

/* --- 在 [buf,len) 查找 key 并解析布尔，返回 1=成功 --- */
static int find_bool_in_buf(const char *buf, unsigned int len,
                            const char *key, int *out_val)
{
    const char *p = NULL;
    if (!find_value_start(buf, len, key, &p)) return 0;
    return parse_bool_token(p, buf + len, out_val);
}

/* --- 在 [buf,len) 查找 key 并解析 u16 数值，返回 1=成功 --- */
static int find_u16_in_buf(const char *buf, unsigned int len,
                           const char *key, unsigned short *out_u16)
{
    const char *p = NULL;
    if (!find_value_start(buf, len, key, &p)) return 0;
    return parse_u16_token(p, buf + len, out_u16);
}

/* --- 在 [buf,len) 查找 key 并解析 x10 温度，返回 1=成功 --- */
static int find_temp_x10_in_buf(const char *buf, unsigned int len,
                                const char *key, unsigned short *out_u16_x10)
{
    const char *p = NULL;
    if (!find_value_start(buf, len, key, &p)) return 0;
    return parse_float_x10_token(p, buf + len, out_u16_x10);
}

void OneNet_RevPro(unsigned char *cmd)
{
//    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0, 0, 0};//qos不需要回复平台，也就不用这行了
    char *req_payload = NULL;
    char *cmdid_topic = NULL;
    unsigned short topic_len = 0, req_len = 0;
    unsigned char qos = 0;
    static unsigned short pkt_id = 0;
    unsigned char type = 0;
    short result = 0;

    /* 临时变量放在块首（C89） */
    int v_bool;
    unsigned short v_u16;
    unsigned short v_x10;

    type = MQTT_UnPacketRecv(cmd);
    switch (type)
    {
    case MQTT_PKT_PUBLISH:
    {
        result = MQTT_UnPacketPublish(cmd, &cmdid_topic, &topic_len,
                                      &req_payload, &req_len, &qos, &pkt_id);
        if (result == 0) {
            /* QoS0：不在接收回调里回 set_reply，避免串扰掉线 */

            /* —— 1) 多路开关：一次性投递 —— */
            if (find_bool_in_buf(req_payload, req_len, "led_slave1", &v_bool) && v_bool != -1)
                RS485_PostLedCmd(0x01, v_bool);
            if (find_bool_in_buf(req_payload, req_len, "led_slave2", &v_bool) && v_bool != -1)
                RS485_PostLedCmd(0x02, v_bool);

            if (find_bool_in_buf(req_payload, req_len, "bump_slave1", &v_bool) && v_bool != -1)
                RS485_PostBumpCmd(0x01, v_bool);
            if (find_bool_in_buf(req_payload, req_len, "bump_slave2", &v_bool) && v_bool != -1)
                RS485_PostBumpCmd(0x02, v_bool);

            if (find_bool_in_buf(req_payload, req_len, "fan_slave1", &v_bool) && v_bool != -1)
                RS485_PostFanCmd(0x01, v_bool);
            if (find_bool_in_buf(req_payload, req_len, "fan_slave2", &v_bool) && v_bool != -1)
                RS485_PostFanCmd(0x02, v_bool);

            /* —— 2) 阈值：能解析到就更新（整型） —— */
            if (find_u16_in_buf(req_payload, req_len, "light_high", &v_u16))
                Limits_Set_LightHigh(v_u16);
            if (find_u16_in_buf(req_payload, req_len, "light_low", &v_u16))
                Limits_Set_LightLow(v_u16);

            if (find_u16_in_buf(req_payload, req_len, "soilHumi_high", &v_u16))
                Limits_Set_SoilHumiHigh(v_u16);
            if (find_u16_in_buf(req_payload, req_len, "soilHumi_low", &v_u16))
                Limits_Set_SoilHumiLow(v_u16);

            if (find_u16_in_buf(req_payload, req_len, "co2_high", &v_u16))
                Limits_Set_CO2High(v_u16);
            if (find_u16_in_buf(req_payload, req_len, "co2_low", &v_u16))
                Limits_Set_CO2Low(v_u16);

            if (find_u16_in_buf(req_payload, req_len, "airHumi_high", &v_u16))
                Limits_Set_AirHumiHigh(v_u16);
            if (find_u16_in_buf(req_payload, req_len, "airHumi_low", &v_u16))
                Limits_Set_AirHumiLow(v_u16);

            /* —— 3) 温度：浮点转 x10 四舍五入 —— */
            if (find_temp_x10_in_buf(req_payload, req_len, "airTemp_high", &v_x10))
                Limits_Set_AirTempHigh_x10(v_x10);
            if (find_temp_x10_in_buf(req_payload, req_len, "airTemp_low", &v_x10))
                Limits_Set_AirTempLow_x10(v_x10);

            /* —— 4) auto_slave —— */
            if (find_bool_in_buf(req_payload, req_len, "auto_slave", &v_bool) && v_bool != -1)
                Limits_Set_AutoSlave((u8)v_bool);

            /* 释放 SDK 缓冲 */
            MQTT_FreeBuffer(cmdid_topic);
            MQTT_FreeBuffer(req_payload);
        }
        break;
    }


    case MQTT_PKT_PUBACK:
        (void)MQTT_UnPacketPublishAck(cmd);
        break;

    case MQTT_PKT_SUBACK:
        (void)MQTT_UnPacketSubscribe(cmd);
        break;

    default:
        result = -1;
        break;
    }

    ESP8266_Clear();
    if (result == -1) return;
}





//此下面为只能同时解析多条开关指令，对于阈值和自动还是一条一条来

///* ===== 工具函数：在文本 s 中用 strstr 查找 key 对应的布尔/0/1（最小实现，C89 兼容） ===== */
//static int find_key_bool(const char *s, const char *key, int *out_val)
//{
//    const char *hit;
//    const char *p;
//    int i;

//    if (!s || !key || !out_val) return 0;
//    *out_val = -1;

//    hit = strstr(s, key);
//    if (!hit) return 0;

//    /* 从 key 末尾向后找 ':'（限制扫描距离，避免跑飞） */
//    p = hit + (int)strlen(key);
//    for (i = 0; i < 128 && p[i] != '\0'; i++) {
//        if (p[i] == ':') { p = p + i + 1; break; }
//    }
//    if (i >= 128 || *p == '\0') return 0;

//    /* 跳过空白和可能的引号（容忍 "true"/true/"0"/0） */
//    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == '\"') p++;

//    /* 解析 true/false/0/1（仅关注首字符即可） */
//    if (p[0]=='t' && p[1]=='r' && p[2]=='u' && p[3]=='e') { *out_val = 1; return 1; }
//    if (p[0]=='f' && p[1]=='a' && p[2]=='l' && p[3]=='s' && p[4]=='e') { *out_val = 0; return 1; }
//    if (p[0]=='1' || (p[0]=='+' && p[1]=='1')) { *out_val = 1; return 1; }
//    if (p[0]=='0' || (p[0]=='+' && p[1]=='0')) { *out_val = 0; return 1; }

//    return 0;
//}
//void OneNet_RevPro(unsigned char *cmd)
//{
//    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0, 0, 0};
//    char *req_payload = NULL;
//    char *cmdid_topic = NULL;
//    unsigned short topic_len = 0, req_len = 0;
//    unsigned char qos = 0;
//    static unsigned short pkt_id = 0;
//    unsigned char type = 0;
//    short result = 0;

//    cJSON *root = NULL, *params = NULL;

//    cJSON *Light_high = NULL;
//    cJSON *Light_low = NULL;
//    cJSON *SoilHumi_high = NULL;
//    cJSON *SoilHumi_low = NULL;
//    cJSON *Co2_high = NULL;
//    cJSON *Co2_low = NULL;
//    cJSON *AirTemp_high = NULL;
//    cJSON *AirTemp_low = NULL;
//    cJSON *AirHumi_high = NULL;
//    cJSON *AirHumi_low = NULL;
//    cJSON *Auto_slave = NULL;

//    /* 为 strstr 做 '\0' 结尾的副本 */
//    char *payload_z = NULL;

//    type = MQTT_UnPacketRecv(cmd);
//    switch (type)
//    {
//    case MQTT_PKT_PUBLISH:
//        result = MQTT_UnPacketPublish(cmd, &cmdid_topic, &topic_len, &req_payload, &req_len, &qos, &pkt_id);
//        if (result == 0)
//        {

//            /* 复制 payload，保证以 '\0' 结尾，供 strstr 使用 */
//            payload_z = (char*)malloc(req_len + 1);
//            if (!payload_z) {
//                printf("OOM for payload_z len=%u\r\n", req_len);
//                MQTT_FreeBuffer(cmdid_topic);
//                MQTT_FreeBuffer(req_payload);
//                break;
//            }
//            memcpy(payload_z, req_payload, req_len);
//            payload_z[req_len] = '\0';

//            /* ===== 用 strstr 直接解析 6 个开关键（一次可多条，同时生效） ===== */
//            {
//                int v = -1;

//                if (find_key_bool(payload_z, "led_slave1", &v) && v != -1) {
//                    RS485_PostLedCmd(0x01, v);
//                }
//                if (find_key_bool(payload_z, "led_slave2", &v) && v != -1) {
//                    RS485_PostLedCmd(0x02, v);
//                }

//                if (find_key_bool(payload_z, "bump_slave1", &v) && v != -1) {
//                    RS485_PostBumpCmd(0x01, v);
//                }
//                if (find_key_bool(payload_z, "bump_slave2", &v) && v != -1) {
//                    RS485_PostBumpCmd(0x02, v);
//                }

//                if (find_key_bool(payload_z, "fan_slave1", &v) && v != -1) {
//                    RS485_PostFanCmd(0x01, v);
//                }
//                if (find_key_bool(payload_z, "fan_slave2", &v) && v != -1) {
//                    RS485_PostFanCmd(0x02, v);
//                }
//            }

//            /* ===== 阈值/自动：保持你原来的 cJSON 逻辑（能 parse 就处理，失败就跳过） ===== */
//            root = cJSON_Parse(payload_z);
//            if (root) {
//                params = cJSON_GetObjectItem(root, "params");
//                if (params) {
//                    Light_high    = cJSON_GetObjectItem(params, "light_high");
//                    Light_low     = cJSON_GetObjectItem(params, "light_low");

//                    SoilHumi_high = cJSON_GetObjectItem(params, "soilhumi_high");
//                    SoilHumi_low  = cJSON_GetObjectItem(params, "soilhumi_low");

//                    Co2_high      = cJSON_GetObjectItem(params, "co2_high");
//                    Co2_low       = cJSON_GetObjectItem(params, "co2_low");

//                    AirTemp_high  = cJSON_GetObjectItem(params, "airtemp_high");
//                    AirTemp_low   = cJSON_GetObjectItem(params, "airtemp_low");

//                    AirHumi_high  = cJSON_GetObjectItem(params, "airhumi_high");
//                    AirHumi_low   = cJSON_GetObjectItem(params, "airhumi_low");

//                    Auto_slave    = cJSON_GetObjectItem(params, "auto_slave");

//                    if (Light_high && Light_high->type == cJSON_Number)    Limits_Set_LightHigh( (u16)Light_high->valueint );
//                    if (Light_low  && Light_low->type  == cJSON_Number)    Limits_Set_LightLow ( (u16)Light_low->valueint  );

//                    if (SoilHumi_high && SoilHumi_high->type == cJSON_Number) Limits_Set_SoilHumiHigh( (u16)SoilHumi_high->valueint );
//                    if (SoilHumi_low  && SoilHumi_low->type  == cJSON_Number) Limits_Set_SoilHumiLow ( (u16)SoilHumi_low->valueint  );

//                    if (Co2_high && Co2_high->type == cJSON_Number)        Limits_Set_CO2High( (u16)Co2_high->valueint );
//                    if (Co2_low  && Co2_low->type  == cJSON_Number)        Limits_Set_CO2Low ( (u16)Co2_low->valueint  );

//                    if (AirHumi_high && AirHumi_high->type == cJSON_Number) Limits_Set_AirHumiHigh( (u16)AirHumi_high->valueint );
//                    if (AirHumi_low  && AirHumi_low->type  == cJSON_Number) Limits_Set_AirHumiLow ( (u16)AirHumi_low->valueint  );

//                    if (AirTemp_high && AirTemp_high->type == cJSON_Number) {
//                        u16 vH = (u16)(AirTemp_high->valuedouble * 10.0 + 0.5);
//                        Limits_Set_AirTempHigh_x10(vH);
//                    }
//                    if (AirTemp_low && AirTemp_low->type == cJSON_Number) {
//                        u16 vL = (u16)(AirTemp_low->valuedouble * 10.0 + 0.5);
//                        Limits_Set_AirTempLow_x10(vL);
//                    }

//                    if (Auto_slave && Auto_slave->type == cJSON_Number)    Limits_Set_AutoSlave( (u8)Auto_slave->valueint );
//                }
//                cJSON_Delete(root);
//            }

//            /* 释放 */
//            free(payload_z);
//            MQTT_FreeBuffer(cmdid_topic);
//            MQTT_FreeBuffer(req_payload);
//        }
//        break;

//    case MQTT_PKT_PUBACK:
//        if (MQTT_UnPacketPublishAck(cmd) == 0) { }
//        break;

//    case MQTT_PKT_SUBACK:
//        (void)MQTT_UnPacketSubscribe(cmd);
//        break;

//    default:
//        result = -1;
//        break;
//    }

//    ESP8266_Clear();
//    if (result == -1) return;
//}









//此下面为一次只能解析一条指令

//void OneNet_RevPro(unsigned char *cmd)
//{
//    MQTT_PACKET_STRUCTURE mqtt_packet = {NULL, 0, 0, 0};
//    char *req_payload = NULL;
//    char *cmdid_topic = NULL;
//    unsigned short topic_len = 0, req_len = 0;
//    unsigned char qos = 0;
//    static unsigned short pkt_id = 0;
//    unsigned char type = 0;
//    short result = 0;

//    cJSON *root = NULL, *params = NULL;
//		
//		
//    cJSON *led_slave1 = NULL;
//		cJSON *led_slave2 = NULL;
//		
//		cJSON *bump_slave1 = NULL;
//		cJSON *bump_slave2 = NULL;
//		
//		cJSON *fan_slave1 = NULL;
//		cJSON *fan_slave2 = NULL;
//		
//		
//		
//		cJSON *Light_high = NULL;
//		cJSON *Light_low = NULL;
//		
//		cJSON *SoilHumi_high = NULL;
//		cJSON *SoilHumi_low = NULL;
//		
//		cJSON *Co2_high = NULL;
//		cJSON *Co2_low = NULL;
//		
//		cJSON *AirTemp_high = NULL;
//		cJSON *AirTemp_low = NULL;
//		
//		cJSON *AirHumi_high = NULL;
//		cJSON *AirHumi_low = NULL;
//		
//		cJSON *Auto_slave = NULL;


//    type = MQTT_UnPacketRecv(cmd);
//    switch (type)
//    {
//    case MQTT_PKT_PUBLISH:
//        result = MQTT_UnPacketPublish(cmd, &cmdid_topic, &topic_len, &req_payload, &req_len, &qos, &pkt_id);
//        if (result == 0)
//        {
//						            /* === 关键：先立即回复平台（避免超时） ===
//             SDK会用 cmdid_topic + req_payload 自动生成 set_reply（含相同id） */
//            if (MQTT_PacketCmdResp(cmdid_topic, req_payload, &mqtt_packet) == 0)
//            {
////                printf("Tips: Send set_reply\r\n");
//                ESP8266_SendData(mqtt_packet._data, mqtt_packet._len);
//                MQTT_DeleteBuffer(&mqtt_packet);
//            }
//						root = cJSON_Parse(req_payload);	
//            if (!root) {
//                printf("Error parsing JSON: %s\n", cJSON_GetErrorPtr());
//                MQTT_FreeBuffer(cmdid_topic);
//                MQTT_FreeBuffer(req_payload);
//                break;
//            }

//            params = cJSON_GetObjectItem(root, "params");
//            if (!params) {
//                printf("Error: \"params\" not found\n");
//                cJSON_Delete(root);
//                MQTT_FreeBuffer(cmdid_topic);
//                MQTT_FreeBuffer(req_payload);
//                break;
//            }

//            /* 执行业务：例如 led_slave1 开/关 */
//            led_slave1 = cJSON_GetObjectItem(params, "led_slave1");
//						
//            if (led_slave1) {
//                if (led_slave1->type == cJSON_True) {//cJSON结构体包含一个type成员，
//																										 //用于标识该 JSON 元素的具体类型（如布尔值、数字、字符串、数组、对象等）
//										RS485_PostLedCmd(0x01,1);// —— 投递API：仅设置闩锁，由调度器在 WRITE_* 阶段真正发帧 ，其余同理
//                    //RS485_RW_Opr(0x01, WRITE, 0x03, 0x01);
//                    //printf("led_slave1 ON\r\n");
//                } else if (led_slave1->type == cJSON_False) {
//										RS485_PostLedCmd(0x01,0);
//                    //RS485_RW_Opr(0x01, WRITE, 0x03, 0x02);
//                    //printf("led_slave1 OFF\r\n");
//                }
//            }
//						led_slave2 = cJSON_GetObjectItem(params, "led_slave2");
//            if (led_slave2) {
//                if (led_slave2->type == cJSON_True) {
//                    RS485_PostLedCmd(0x02,1);
//                    //printf("led_slave2 ON\r\n");
//                } else if (led_slave2->type == cJSON_False) {
//                    RS485_PostLedCmd(0x02,0);
//                    //printf("led_slave2 OFF\r\n");
//                }
//            }
//						
//						
//						bump_slave1 = cJSON_GetObjectItem(params, "bump_slave1");
//            if (bump_slave1) {
//                if (bump_slave1->type == cJSON_True) {
//                    RS485_PostBumpCmd(0x01,1);
//                    //printf("bump_slave1 ON\r\n");
//                } else if (bump_slave1->type == cJSON_False) {
//                    RS485_PostBumpCmd(0x01,0);
//                    //printf("bump_slave1 OFF\r\n");
//                }
//            }
//						bump_slave2 = cJSON_GetObjectItem(params, "bump_slave2");
//            if (bump_slave2) {
//                if (bump_slave2->type == cJSON_True) {
//                    RS485_PostBumpCmd(0x02,1);
//                    //printf("bump_slave2 ON\r\n");
//                } else if (bump_slave2->type == cJSON_False) {
//                    RS485_PostBumpCmd(0x02,0);
//                    //printf("bump_slave2 OFF\r\n");
//                }
//            }
//						
//						
//						fan_slave1 = cJSON_GetObjectItem(params, "fan_slave1");
//            if (fan_slave1) {
//                if (fan_slave1->type == cJSON_True) {
//                    RS485_PostFanCmd(0x01,1);
//                    //printf("fan_slave1 ON\r\n");
//                } else if (fan_slave1->type == cJSON_False) {
//                    RS485_PostFanCmd(0x01,0);
//                    //printf("fan_slave1 OFF\r\n");
//                }
//            }
//						fan_slave2 = cJSON_GetObjectItem(params, "fan_slave2");
//            if (fan_slave2) {
//                if (fan_slave2->type == cJSON_True) {
//                    RS485_PostFanCmd(0x02,1);
//                    //printf("fan_slave2 ON\r\n");
//                } else if (fan_slave2->type == cJSON_False) {
//                    RS485_PostFanCmd(0x02,0);
//                    //printf("fan_slave2 OFF\r\n");
//                }
//            }
//						
//						
//						//整型用四舍五入存 uint16_t，温度用 float 直接
//						
//						/* 从 params 中取字段（已声明的 cJSON* 变量） */
//						Light_high    = cJSON_GetObjectItem(params, "light_high");
//						Light_low     = cJSON_GetObjectItem(params, "light_low");

//						SoilHumi_high = cJSON_GetObjectItem(params, "soilhumi_high");
//						SoilHumi_low  = cJSON_GetObjectItem(params, "soilhumi_low");

//						Co2_high      = cJSON_GetObjectItem(params, "co2_high");
//						Co2_low       = cJSON_GetObjectItem(params, "co2_low");

//						AirTemp_high  = cJSON_GetObjectItem(params, "airtemp_high");
//						AirTemp_low   = cJSON_GetObjectItem(params, "airtemp_low");

//						AirHumi_high  = cJSON_GetObjectItem(params, "airhumi_high");
//						AirHumi_low   = cJSON_GetObjectItem(params, "airhumi_low");
//						
//						Auto_slave    = cJSON_GetObjectItem(params, "auto_slave");

//						/* 依次判断并赋值*/
//						/* 整数阈值：直接塞 u16 */
//						if (Light_high && Light_high->type == cJSON_Number)    Limits_Set_LightHigh( (u16)Light_high->valueint );
//						if (Light_low  && Light_low->type  == cJSON_Number)    Limits_Set_LightLow ( (u16)Light_low->valueint  );

//						if (SoilHumi_high && SoilHumi_high->type == cJSON_Number) Limits_Set_SoilHumiHigh( (u16)SoilHumi_high->valueint );
//						if (SoilHumi_low  && SoilHumi_low->type  == cJSON_Number) Limits_Set_SoilHumiLow ( (u16)SoilHumi_low->valueint  );

//						if (Co2_high && Co2_high->type == cJSON_Number)        Limits_Set_CO2High( (u16)Co2_high->valueint );
//						if (Co2_low  && Co2_low->type  == cJSON_Number)        Limits_Set_CO2Low ( (u16)Co2_low->valueint  );

//						if (AirHumi_high && AirHumi_high->type == cJSON_Number) Limits_Set_AirHumiHigh( (u16)AirHumi_high->valueint );
//						if (AirHumi_low  && AirHumi_low->type  == cJSON_Number) Limits_Set_AirHumiLow ( (u16)AirHumi_low->valueint  );

//						/* 温度（JSON 上送若是浮点℃）：×10 转整型再存 */
//						if (AirTemp_high && AirTemp_high->type == cJSON_Number) {
//								u16 v = (u16)(AirTemp_high->valuedouble * 10.0 + 0.5);
//								Limits_Set_AirTempHigh_x10(v);
//						}
//						if (AirTemp_low && AirTemp_low->type == cJSON_Number) {
//								u16 v = (u16)(AirTemp_low->valuedouble * 10.0 + 0.5);
//								Limits_Set_AirTempLow_x10(v);
//						}

//						/* auto_slave（0/1）：变化即写 EEPROM + 刷缓存 + 若在菜单页同步刷新 OLED */
//						if (Auto_slave && Auto_slave->type == cJSON_Number)    Limits_Set_AutoSlave( (u8)Auto_slave->valueint );

//					
//            cJSON_Delete(root);
//            MQTT_FreeBuffer(cmdid_topic);
//            MQTT_FreeBuffer(req_payload);
//        }
//        break;

//    case MQTT_PKT_PUBACK:
//        if (MQTT_UnPacketPublishAck(cmd) == 0) {  }
//        break;

//    case MQTT_PKT_SUBACK:
//        (void)MQTT_UnPacketSubscribe(cmd);
//        break;

//    default:
//        result = -1;
//        break;
//    }

//    ESP8266_Clear();
//    if (result == -1) return;
//}


/*判断onetnet是否连接成功*/
/*0 OK ;  !0 error*/
uint8_t onenet_state(){
	return OneNet_DevLink();
}

