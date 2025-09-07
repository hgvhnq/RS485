#ifndef __MENU_H
#define __MENU_H			

#include "sys.h"	 				

//#include "menu.h"      /* 本文件对外接口声明 */

#include "onenet.h"
#include "oled.h"      /* OLED_ShowString / OLED_Clear */
#include "AT24C02.h"   /* EE_ReadU16 + EE_ADDR_* 宏 */
#include "key.h"       /* KeyScan / PRES_up/down/enter/back */
#include <stdio.h>     /* snprintf */
#include <string.h>    /* memset */


void UI_OnAutoModeChanged(void);//外部回调：Auto 模式变化
void UI_HandleKeys(void);     /* 供 main() 调用 */
void UI_MenuEnter(void);      /* 供连接成功后调用 */
void UI_Tick_1000ms(void);     /* 供 1000ms 定时调用（自动刷新可见行） */

#endif	 
