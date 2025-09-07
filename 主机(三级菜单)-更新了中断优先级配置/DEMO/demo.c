
#include "demo.h"
#include "key.h"
#include "rs485.h"
#include "usart.h"
#include "delay.h"
#include "onenet.h"
#include "AT24C02.h"


/* 帧参数/寄存器映射（按你的从机协议） */
#define SLAVE1_ADDR   0x01
#define SLAVE2_ADDR   0x02

#define REG_BUMP      0x01
#define REG_FAN       0x02
#define REG_LED       0x03

#define CMD_ON        0x01
#define CMD_OFF       0x02
#define RS_NOP_VALUE  0x00  //无处理


#define READ_RSP_TIMEOUT_MS   60   // 读帧超时(按从机响应速度调)
#define WRITE_POST_GUARD_MS   15   // 写后给从机处理时间，防止粘帧
#define T35_GUARD_MS          5    // t3.5 帧间隔（9600bps≈4ms，取5ms）


extern uint8_t RS485Busy;// 正在收/发
extern u8 From_Flag;   // 用于“帧接收完成”
extern volatile u32 g_ms;//1ms 时基（TIM3中断自增：g_ms++）

extern u8 auto_slave;//main.c


uint16_t fan_on;
uint16_t fan_off;


//-------------
//状态机（只做 4 件事：读1→写1→读2→写2）
typedef enum {
    RS_PHASE_READ_S1 = 0,
    RS_PHASE_WRITE_S1,
    RS_PHASE_READ_S2,
    RS_PHASE_WRITE_S2,
} rs_phase_t;

static rs_phase_t phase = RS_PHASE_READ_S1;

static uint8_t  waiting_rsp = 0;
static uint32_t phase_deadline_ms = 0;   // 当前阶段的超时时刻



// 发一条写命令（安全：检查空闲 + t3.5），成功返回1
static int RS485_TryWrite(uint8_t addr, uint16_t reg, uint16_t val)//自动模式使用
{		static uint32_t guard_until = 0;
	
    if (RS485Busy) return 0;

    if (g_ms < guard_until) return 0;

    RS485_RW_Opr(addr, WRITE, reg, val);
    guard_until = g_ms + T35_GUARD_MS;  // 记录一次活动
    return 1;
}


//只决定并尝试发一条写命令
// 返回：1=本轮确实发出了一条写命令；0=无需/未能发（留给下次）

static int auto_issue_one_cmd_slave1(u16 *R)
{
    u16 light_low_e, light_high_e;
    u16 soilHumi_low_e, soilHumi_high_e;
    u16 co2_low_e, co2_high_e;
    u16 airHumi_low_e, airHumi_high_e;
    u16 airTemp_high_x10, airTemp_low_x10;


    /* 从缓存取值（不触发 I2C 读） */
    light_low_e       = Limits_Get_LightLow();
    light_high_e      = Limits_Get_LightHigh();
    soilHumi_low_e    = Limits_Get_SoilHumiLow();
    soilHumi_high_e   = Limits_Get_SoilHumiHigh();
    co2_low_e         = Limits_Get_CO2Low();
    co2_high_e        = Limits_Get_CO2High();
    airHumi_low_e     = Limits_Get_AirHumiLow();
    airHumi_high_e    = Limits_Get_AirHumiHigh();
    airTemp_high_x10  = Limits_Get_AirTempHigh_x10();
    airTemp_low_x10   = Limits_Get_AirTempLow_x10();

    /* 原有控制逻辑……（保持不变） */    
		if (!R[6] && R[1] < soilHumi_low_e) {
        if (RS485_TryWrite(0x01, 0x01, 0x01)) { R[6] = 1; return 1; }
    } else if (R[6] && R[1] > soilHumi_high_e) {
        if (RS485_TryWrite(0x01, 0x01, 0x02)) { R[6] = 0; return 1; }
    }
		
    if (!R[8] && R[0] < light_low_e) {
        if (RS485_TryWrite(0x01, 0x03, 0x01)) { R[8] = 1; return 1; }
    } else if (R[8] && R[0] > light_high_e) {
        if (RS485_TryWrite(0x01, 0x03, 0x02)) { R[8] = 0; return 1; }
    }



    fan_on  = (R[4] >= airTemp_high_x10) || (R[5] >= airHumi_high_e) || (R[3] >= co2_high_e);
    fan_off = (R[4] <= airTemp_low_x10)  && (R[5] <= airHumi_low_e)  && (R[3] <= co2_low_e);

    if (!R[7] && fan_on) {
        if (RS485_TryWrite(0x01, 0x02, 0x01)) { R[7] = 1; return 1; }
    } else if (R[7] && fan_off) {
        if (RS485_TryWrite(0x01, 0x02, 0x02)) { R[7] = 0; return 1; }
    }
    return 0;
}

/* ---------- slave2（同样替换为缓存） ---------- */
static int auto_issue_one_cmd_slave2(u16 *R)
{
    u16 light_low_e, light_high_e;
    u16 soilHumi_low_e, soilHumi_high_e;
    u16 co2_low_e, co2_high_e;
    u16 airHumi_low_e, airHumi_high_e;
    u16 airTemp_high_x10, airTemp_low_x10;


    light_low_e       = Limits_Get_LightLow();
    light_high_e      = Limits_Get_LightHigh();
    soilHumi_low_e    = Limits_Get_SoilHumiLow();
    soilHumi_high_e   = Limits_Get_SoilHumiHigh();
    co2_low_e         = Limits_Get_CO2Low();
    co2_high_e        = Limits_Get_CO2High();
    airHumi_low_e     = Limits_Get_AirHumiLow();
    airHumi_high_e    = Limits_Get_AirHumiHigh();
    airTemp_high_x10  = Limits_Get_AirTempHigh_x10();
    airTemp_low_x10   = Limits_Get_AirTempLow_x10();

    if (!R[8] && R[0] < light_low_e) {
        if (RS485_TryWrite(0x02, 0x03, 0x01)) { R[8] = 1; return 1; }
    } else if (R[8] && R[0] > light_high_e) {
        if (RS485_TryWrite(0x02, 0x03, 0x02)) { R[8] = 0; return 1; }
    }

    if (!R[6] && R[1] < soilHumi_low_e) {
        if (RS485_TryWrite(0x02, 0x01, 0x01)) { R[6] = 1; return 1; }
    } else if (R[6] && R[1] > soilHumi_high_e) {
        if (RS485_TryWrite(0x02, 0x01, 0x02)) { R[6] = 0; return 1; }
    }

    fan_on  = (R[4] >= airTemp_high_x10) || (R[5] >= airHumi_high_e) || (R[3] >= co2_high_e);
    fan_off = (R[4] <= airTemp_low_x10)  && (R[5] <= airHumi_low_e)  && (R[3] <= co2_low_e);

    if (!R[7] && fan_on) {
        if (RS485_TryWrite(0x02, 0x02, 0x01)) { R[7] = 1; return 1; }
    } else if (R[7] && fan_off) {
        if (RS485_TryWrite(0x02, 0x02, 0x02)) { R[7] = 0; return 1; }
    }
    return 0;
}


void RS485_Scheduler_Task(void)
{
    switch (phase)
    {
    /* ---------------- S1: Read ---------------- */
    case RS_PHASE_READ_S1:
        if (!waiting_rsp && RS485Busy == 0) {
            RS485_RW_Opr(0x01, READ, 0x00, 0x09);          /* 0x03 读 S1 数据窗口 */
            waiting_rsp = 1;
            phase_deadline_ms = g_ms + READ_RSP_TIMEOUT_MS;
        } else if (waiting_rsp) {
            if (From_Flag || g_ms >= phase_deadline_ms) {
                From_Flag   = 0;
                waiting_rsp = 0;
                phase = RS_PHASE_WRITE_S1;
            }
        }
        break;

    /* ---------------- S1: Write ---------------- */
    case RS_PHASE_WRITE_S1:
        if (waiting_rsp) {
            if (From_Flag || g_ms >= phase_deadline_ms) {
                From_Flag   = 0;
                waiting_rsp = 0;
                phase = RS_PHASE_READ_S2;
            }
            break;
        }

        if (RS485Busy == 0) {
            /* 1) 手动（云端）优先：统一 0x10，多寄存器一帧 */
            const int has_cloud =
                (bump1_pending != -1) || (fan1_pending != -1) || (led1_pending != -1);

            if (has_cloud) {
                u16 vals[3];
                vals[0] = (bump1_pending == -1) ? RS_NOP_VALUE : (bump1_pending ? CMD_ON : CMD_OFF);
                vals[1] = (fan1_pending  == -1) ? RS_NOP_VALUE : (fan1_pending  ? CMD_ON : CMD_OFF);
                vals[2] = (led1_pending  == -1) ? RS_NOP_VALUE : (led1_pending  ? CMD_ON : CMD_OFF);

                if (RS485_TryWriteMulti(SLAVE1_ADDR, REG_BUMP, vals, 3)) {
                    if (bump1_pending != -1) bump1_pending = -1;
                    if (fan1_pending  != -1) fan1_pending  = -1;
                    if (led1_pending  != -1) led1_pending  = -1;
                    waiting_rsp = 1;
                    phase_deadline_ms = g_ms + READ_RSP_TIMEOUT_MS;
                }
                break; /* 每阶段只发一帧 */
            }

            /* 2) 自动策略：每阶段尝试发一条 */
            if (auto_slave) {
                if (auto_issue_one_cmd_slave1(ReadDateVal_slave1)) {
                    waiting_rsp = 1;
                    phase_deadline_ms = g_ms + READ_RSP_TIMEOUT_MS;
                    break;
                }
            }
        }

        /* 3) 没有要写，进入读 S2 */
        if (!waiting_rsp) phase = RS_PHASE_READ_S2;
        break;

    /* ---------------- S2: Read ---------------- */
    case RS_PHASE_READ_S2:
        if (!waiting_rsp && RS485Busy == 0) {
            RS485_RW_Opr(0x02, READ, 0x00, 0x09);          /* 0x03 读 S2 数据窗口 */
            waiting_rsp = 1;
            phase_deadline_ms = g_ms + READ_RSP_TIMEOUT_MS;
        } else if (waiting_rsp) {
            if (From_Flag || g_ms >= phase_deadline_ms) {
                From_Flag   = 0;
                waiting_rsp = 0;
                phase = RS_PHASE_WRITE_S2;
            }
        }
        break;

    /* ---------------- S2: Write ---------------- */
    case RS_PHASE_WRITE_S2:
        if (waiting_rsp) {
            if (From_Flag || g_ms >= phase_deadline_ms) {
                From_Flag   = 0;
                waiting_rsp = 0;
                phase = RS_PHASE_READ_S1;
            }
            break;
        }

        if (RS485Busy == 0) {
            const int has_cloud =
                (bump2_pending != -1) || (fan2_pending != -1) || (led2_pending != -1);

            if (has_cloud) {
                u16 vals[3];
                vals[0] = (bump2_pending == -1) ? RS_NOP_VALUE : (bump2_pending ? CMD_ON : CMD_OFF);
                vals[1] = (fan2_pending  == -1) ? RS_NOP_VALUE : (fan2_pending  ? CMD_ON : CMD_OFF);
                vals[2] = (led2_pending  == -1) ? RS_NOP_VALUE : (led2_pending  ? CMD_ON : CMD_OFF);

                if (RS485_TryWriteMulti(SLAVE2_ADDR, REG_BUMP, vals, 3)) {
                    if (bump2_pending != -1) bump2_pending = -1;
                    if (fan2_pending  != -1) fan2_pending  = -1;
                    if (led2_pending  != -1) led2_pending  = -1;
                    waiting_rsp = 1;
                    phase_deadline_ms = g_ms + READ_RSP_TIMEOUT_MS;
                }
                break;
            }

            if (auto_slave) {
                if (auto_issue_one_cmd_slave2(ReadDateVal_slave2)) {
                    waiting_rsp = 1;
                    phase_deadline_ms = g_ms + READ_RSP_TIMEOUT_MS;
                    break;
                }
            }
        }

        if (!waiting_rsp) phase = RS_PHASE_READ_S1;
        break;

    default:
        waiting_rsp = 0;
        From_Flag   = 0;
        phase       = RS_PHASE_READ_S1;
        break;
    }
}





/****************************************************************************************************
 * 函数名称： void TestOpr(void)
 * 入口参数：无
 * 返回  值：无
 * 功能说明：用按键模拟实现 和从机通读测试，从机可用PC机的串口调试助手来接收，应答等操作
 *           READ按键按下后，向从机(PC模拟)发送读命令  从机(PC端模拟应答)后，按键再按方有效
 *			 WRITE按键按下后，向从机(PC模拟)发送写命令 从机(PC端模拟应答)后，按键再按方有效
 ***************************************************************************************************/
//void TestOpr(void)
//{
//	u8 ucKeyVal = 0;
//	
//	if (!RS485Busy)								//判断485总线状态 0空闲 1忙
//	{
//		ucKeyVal = KeyScan(0);					//获取按键值
//		if (ucKeyVal == PRES_READ)				//按下读按键  PB4
//		{
//			RS485_RW_Opr(0x01,READ,0X00,0X09);	//向地址为01的从机发送读命令，读取从机寄存器01保存的数据 长度为9个字节
//			//从0x0x开始读x个字节
//		}
//		else if (ucKeyVal == PRES_WRITE1)		//按下写按键1  PB5
//		{
//			RS485_RW_Opr(0x01,WRITE,0X01,0x56);	//向地址为01的从机发送写命令，向从机寄存器01的地方写入0x55
//		}
//		else if(ucKeyVal == PRES_WRITE2)			//按下写按键2  PB8
//		{
//			RS485_RW_Opr(0x02,WRITE,0X01,0x55);	//向地址为02的从机发送写命令，向从机寄存器01的地方写入0x55
//		}
//	}
//}

