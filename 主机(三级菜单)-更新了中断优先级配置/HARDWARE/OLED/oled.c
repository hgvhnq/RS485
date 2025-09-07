#include "oled.h"
//#include "stdlib.h"
#include "oledfont.h"
#include "delay.h"

/*****************辰哥单片机设计******************
											STM32
 * 文件			:	OLED显示屏c文件                     
 * 版本			: V1.0
 * 日期			: 2024.8.7
 * MCU			:	STM32F103C8T6
 * 接口			:	见代码							
 * BILIBILI	:	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥 

**********************BEGIN***********************/

u8 OLED_GRAM[144][8]; // OLED显存数组 [128列×8页] (实际支持128x64分辨率)

/**
 * @brief 颜色反显控制
 * @param i: 0=正常显示, 1=反色显示
 * @note 通过发送不同的命令控制显示模式
 */
void OLED_ColorTurn(u8 i)
{
	if(i == 0) {
		OLED_WR_Byte(0xA6, OLED_CMD); // 正常显示命令
	} else if(i == 1) {
		OLED_WR_Byte(0xA7, OLED_CMD); // 反色显示命令
	}
}

/**
 * @brief 屏幕旋转180度
 * @param i: 0=正常方向, 1=180度旋转
 * @note 通过设置扫描方向和段重映射实现旋转
 */
void OLED_DisplayTurn(u8 i)
{
	if(i == 0) {
		OLED_WR_Byte(0xC8, OLED_CMD); // 正常方向扫描 (COM0到COM63)
		OLED_WR_Byte(0xA1, OLED_CMD); // 正常段重映射 (SEG0到SEG127)
	} else if(i == 1) {
		OLED_WR_Byte(0xC0, OLED_CMD); // 反向扫描 (COM63到COM0)
		OLED_WR_Byte(0xA0, OLED_CMD); // 反向段重映射 (SEG127到SEG0)
	}
}

/**
 * @brief I2C延时函数
 * @note 用于I2C时序控制的小延时
 */
void IIC_delay(void)
{
	u8 t = 3;
	while(t--); // 简单延时约3个CPU周期
}

/**
 * @brief I2C起始信号
 * @note 产生I2C通信的起始条件
 */
void OLED_I2C_Start(void)
{
	OLED_SDA_Set(); // SDA高
	OLED_SCL_Set(); // SCL高
	IIC_delay();
	OLED_SDA_Clr(); // SDA拉低 -> 起始条件
	IIC_delay();
	OLED_SCL_Clr(); // SCL拉低，准备传输数据
	IIC_delay();
}

/**
 * @brief I2C停止信号
 * @note 产生I2C通信的停止条件
 */
void OLED_I2C_Stop(void)
{
	OLED_SDA_Clr(); // SDA低
	OLED_SCL_Set(); // SCL高
	IIC_delay();
	OLED_SDA_Set(); // SDA拉高 -> 停止条件
}

/**
 * @brief 等待I2C应答信号
 * @note 检测从设备的应答信号
 */
void OLED_I2C_WaitAck(void)
{
	OLED_SDA_Set(); // 释放SDA线
	IIC_delay();
	OLED_SCL_Set(); // SCL高电平期间检测应答
	IIC_delay();
	OLED_SCL_Clr(); // SCL拉低，结束应答检测
	IIC_delay();
}

/**
 * @brief 发送一个字节
 * @param dat: 要发送的数据字节
 * @note 按照MSB先发的顺序发送8位数据
 */
void OLED_Send_Byte(u8 dat)
{
	u8 i;
	for(i = 0; i < 8; i++) {
		if(dat & 0x80) {        // 从最高位开始发送
			OLED_SDA_Set(); // 发送1
		} else {
			OLED_SDA_Clr(); // 发送0
		}
		IIC_delay();
		OLED_SCL_Set(); // 时钟上升沿锁存数据
		IIC_delay();
		OLED_SCL_Clr(); // 时钟拉低，准备下一位
		dat <<= 1;      // 左移准备下一位
	}
}

/**
 * @brief 向OLED写入字节
 * @param dat: 要写入的数据
 * @param mode: 写入模式 (OLED_CMD/OLED_DATA)
 * @note 完整I2C通信流程：起始信号->设备地址->控制字节->数据->停止信号
 */
void OLED_WR_Byte(u8 dat, u8 mode)
{
	OLED_I2C_Start();              // 起始信号
	OLED_Send_Byte(0x78);          // OLED设备地址 (0x3C<<1)
	OLED_I2C_WaitAck();            // 等待应答
	if(mode) {
		OLED_Send_Byte(0x40);  // 数据模式
	} else {
		OLED_Send_Byte(0x00);  // 命令模式
	}
	OLED_I2C_WaitAck();            // 等待应答
	OLED_Send_Byte(dat);           // 发送实际数据
	OLED_I2C_WaitAck();            // 等待应答
	OLED_I2C_Stop();               // 停止信号
}

/**
 * @brief 开启OLED显示
 * @note 使能电荷泵并点亮屏幕
 */
void OLED_DisPlay_On(void)
{
	OLED_WR_Byte(0x8D, OLED_CMD); // 电荷泵使能命令
	OLED_WR_Byte(0x14, OLED_CMD); // 开启电荷泵
	OLED_WR_Byte(0xAF, OLED_CMD); // 点亮屏幕
}

/**
 * @brief 关闭OLED显示
 * @note 关闭电荷泵并熄灭屏幕
 */
void OLED_DisPlay_Off(void)
{
	OLED_WR_Byte(0x8D, OLED_CMD); // 电荷泵使能命令
	OLED_WR_Byte(0x10, OLED_CMD); // 关闭电荷泵
	OLED_WR_Byte(0xAE, OLED_CMD); // 关闭屏幕
}

/**
 * @brief 更新显存到OLED
 * @note 将GRAM缓存内容刷新到OLED物理屏幕
 */
void OLED_Refresh(void)
{
	u8 i, n;
	for(i = 0; i < 8; i++) {          // 遍历8页(每页8行)
		OLED_WR_Byte(0xB0 + i, OLED_CMD); // 设置页地址 (0xB0~0xB7)
		OLED_WR_Byte(0x00, OLED_CMD);     // 设置列地址低4位
		OLED_WR_Byte(0x10, OLED_CMD);     // 设置列地址高4位
		
		OLED_I2C_Start();
		OLED_Send_Byte(0x78);             // OLED设备地址
		OLED_I2C_WaitAck();
		OLED_Send_Byte(0x40);             // 数据连续写入模式
		OLED_I2C_WaitAck();
		
		// 发送整页数据(128列)
		for(n = 0; n < 128; n++) {
			OLED_Send_Byte(OLED_GRAM[n][i]);
			OLED_I2C_WaitAck();
		}
		OLED_I2C_Stop();
	}
}

/**
 * @brief 清屏函数
 * @note 清除显存并刷新屏幕
 */
void OLED_Clear(void)
{
	u8 i, n;
	for(i = 0; i < 8; i++) {          // 遍历所有页
		for(n = 0; n < 128; n++) {    // 遍历所有列
			OLED_GRAM[n][i] = 0;  // 清除显存数据
		}
	}
	OLED_Refresh(); // 刷新物理屏幕
}

/**
 * @brief 画点函数
 * @param x: 横坐标 (0~127)
 * @param y: 纵坐标 (0~63)
 * @param t: 1=画点(亮), 0=清除点(暗)
 * @note 修改显存GRAM，需要手动刷新才能显示
 */
void OLED_DrawPoint(u8 x, u8 y, u8 t)
{
	u8 i, m, n;
	i = y / 8;       // 计算所在页(每页8行)
	m = y % 8;       // 计算页内行偏移
	n = 1 << m;      // 生成对应位的掩码
	
	if(t) {
		OLED_GRAM[x][i] |= n;  // 置1：画亮点
	} else {
		// 清点操作需要避免影响其他位
		OLED_GRAM[x][i] = ~OLED_GRAM[x][i]; // 取反
		OLED_GRAM[x][i] |= n;               // 设置目标位
		OLED_GRAM[x][i] = ~OLED_GRAM[x][i]; // 取反恢复，目标位清零
	}
	// 注意：此处注释了自动刷新，需要手动调用OLED_Refresh()
}

/**
 * @brief 画线函数
 * @param x1,y1: 起点坐标
 * @param x2,y2: 结束坐标
 * @param mode: 1=画线, 0=清除线
 * @note 使用Bresenham算法实现直线绘制
 */
void OLED_DrawLine(u8 x1, u8 y1, u8 x2, u8 y2, u8 mode)
{
	u16 t; 
	int xerr = 0, yerr = 0, delta_x, delta_y, distance;
	int incx, incy, uRow = x1, uCol = y1;
	
	delta_x = x2 - x1; // X方向增量
	delta_y = y2 - y1; // Y方向增量
	
	// 确定X方向单步值
	if(delta_x > 0) incx = 1;
	else if(delta_x == 0) incx = 0; // 垂直线
	else {incx = -1; delta_x = -delta_x;}
	
	// 确定Y方向单步值
	if(delta_y > 0) incy = 1;
	else if(delta_y == 0) incy = 0; // 水平线
	else {incy = -1; delta_y = -delta_y;}
	
	// 选择基本步进轴
	distance = (delta_x > delta_y) ? delta_x : delta_y;
	
	// 循环绘制点
	for(t = 0; t <= distance; t++) {
		OLED_DrawPoint(uRow, uCol, mode); // 画点
		
		xerr += delta_x;
		yerr += delta_y;
		
		if(xerr > distance) {
			xerr -= distance;
			uRow += incx; // X方向步进
		}
		if(yerr > distance) {
			yerr -= distance;
			uCol += incy; // Y方向步进
		}
	}
}

/**
 * @brief 画圆函数
 * @param x,y: 圆心坐标
 * @param r: 圆的半径
 * @note 使用中点圆算法绘制八分圆并对称填充
 */
void OLED_DrawCircle(u8 x, u8 y, u8 r)
{
	int a = 0, b = r, num;
	while(2 * b * b >= r * r) { // 中点圆算法判断条件
		// 绘制八个对称点
		OLED_DrawPoint(x + a, y - b, 1); // 右下
		OLED_DrawPoint(x - a, y - b, 1); // 左下
		OLED_DrawPoint(x - a, y + b, 1); // 左上
		OLED_DrawPoint(x + a, y + b, 1); // 右上
		
		OLED_DrawPoint(x + b, y + a, 1); // 右上
		OLED_DrawPoint(x + b, y - a, 1); // 右下
		OLED_DrawPoint(x - b, y - a, 1); // 左下
		OLED_DrawPoint(x - b, y + a, 1); // 左上
		
		a++;
		num = (a * a + b * b) - r * r; // 计算与圆心的距离误差
		
		if(num > 0) { // 误差过大，调整Y值
			b--;
			a--;
		}
	}
}

/**
 * @brief 显示一个字符
 * @param x,y: 起始坐标
 * @param chr: 要显示的字符
 * @param size1: 字体大小 (8/12/16/24)
 * @param mode: 0=反色显示, 1=正常显示
 * @note 支持多种字体大小，从字库中提取点阵数据
 */
void OLED_ShowChar(u8 x, u8 y, u8 chr, u8 size1, u8 mode)
{
	u8 i, m, temp, size2, chr1;
	u8 x0 = x, y0 = y; // 保存起始坐标
	
	// 计算字符点阵数据大小
	if(size1 == 8) {
		size2 = 6; // 6x8字体宽度6字节
	} else {
		size2 = (size1 / 8 + ((size1 % 8) ? 1 : 0)) * (size1 / 2);
	}
	
	chr1 = chr - ' '; // 计算字库索引 (ASCII从空格开始)
	
	// 遍历字符的每个字节
	for(i = 0; i < size2; i++) {
		// 根据字体大小选择字库
		if(size1 == 8) {
			temp = asc2_0806[chr1][i]; // 6x8字体
		} else if(size1 == 12) {
			temp = asc2_1206[chr1][i]; // 6x12字体
		} else if(size1 == 16) {
			temp = asc2_1608[chr1][i]; // 8x16字体
		} else if(size1 == 24) {
			temp = asc2_2412[chr1][i]; // 12x24字体
		} else return;
		
		// 逐位绘制点
		for(m = 0; m < 8; m++) {
			if(temp & 0x01) { // 最低位为1
				OLED_DrawPoint(x, y, mode); // 正常模式画点
			} else {
				OLED_DrawPoint(x, y, !mode); // 反色模式画点
			}
			temp >>= 1; // 处理下一位
			y++;        // Y坐标下移
		}
		x++; // X坐标右移
		
		// 多行字体换行处理
		if((size1 != 8) && ((x - x0) == size1 / 2)) {
			x = x0;      // X回起始位置
			y0 = y0 + 8; // Y下移8像素
		}
		y = y0; // Y坐标复位
	}
	OLED_Refresh(); // 刷新显示
}

/**
 * @brief 显示字符串
 * @param x,y: 起点坐标  
 * @param chr: 字符串起始地址 
 * @param size1: 字体大小 
 * @param mode: 0=反色显示, 1=正常显示
 * @note 连续显示字符直到遇到非ASCII字符
 */
void OLED_ShowString(u8 x, u8 y, u8 *chr, u8 size1, u8 mode)
{
	// 只显示可打印ASCII字符 (空格到波浪号)
	while((*chr >= ' ') && (*chr <= '~')) {
		OLED_ShowChar(x, y, *chr, size1, mode);
		
		// 根据字体计算下一个字符位置
		if(size1 == 8) {
			x += 6; // 6x8字体宽度6像素
		} else {
			x += size1 / 2; // 其他字体宽度为size1/2
		}
		chr++; // 指向下一个字符
	}
}

/**
 * @brief 计算m的n次幂
 * @param m: 底数
 * @param n: 指数
 * @return m^n的结果
 */
u32 OLED_Pow(u8 m, u8 n)
{
	u32 result = 1;
	while(n--) {
		result *= m;
	}
	return result;
}

/**
 * @brief 显示数字
 * @param x,y: 起点坐标
 * @param num: 要显示的数字
 * @param len: 数字的位数
 * @param size1: 字体大小
 * @param mode: 0=反色显示, 1=正常显示
 * @note 支持固定位数显示，不足位补零
 */
void OLED_ShowNum(u8 x, u8 y, u32 num, u8 len, u8 size1, u8 mode)
{
	u8 t, temp, m = 0;
	if(size1 == 8) m = 2; // 小字体额外间距
	
	for(t = 0; t < len; t++) {
		// 提取每一位数字
		temp = (num / OLED_Pow(10, len - t - 1)) % 10;
		
		if(temp == 0) {
			OLED_ShowChar(x + (size1/2 + m) * t, y, '0', size1, mode);
		} else {
			OLED_ShowChar(x + (size1/2 + m) * t, y, temp + '0', size1, mode);
		}
	}
}

/**
 * @brief 显示汉字
 * @param x,y: 起点坐标
 * @param num: 汉字在字库中的索引
 * @param size1: 字体大小 (16/24/32/64)
 * @param mode: 0=反色显示, 1=正常显示
 * @note 从汉字字库中提取点阵数据显示
 */
void OLED_ShowChinese(u8 x, u8 y, u8 num, u8 size1, u8 mode)
{
	u8 m, temp;
	u8 x0 = x, y0 = y; // 保存起始位置
	u16 i, size3 = (size1 / 8 + ((size1 % 8) ? 1 : 0)) * size1; // 计算点阵数据大小
	
	for(i = 0; i < size3; i++) {
		// 根据字体大小选择字库
		if(size1 == 16) {
			temp = Hzk1[num][i]; // 16x16字体
		} else if(size1 == 24) {
			temp = Hzk2[num][i]; // 24x24字体
		} else if(size1 == 32) {
			temp = Hzk3[num][i]; // 32x32字体
		} else if(size1 == 64) {
			temp = Hzk4[num][i]; // 64x64字体
		} else return;
		
		// 逐位绘制
		for(m = 0; m < 8; m++) {
			if(temp & 0x01) {
				OLED_DrawPoint(x, y, mode);
			} else {
				OLED_DrawPoint(x, y, !mode);
			}
			temp >>= 1; // 处理下一位
			y++;       // Y坐标下移
		}
		x++; // X坐标右移
		
		// 换行处理
		if((x - x0) == size1) {
			x = x0;      // X回起始位置
			y0 += 8;     // Y下移8像素
		}
		y = y0; // Y坐标复位
	}
	OLED_Refresh(); // 刷新显示
}

/**
 * @brief 滚动显示汉字
 * @param num: 显示汉字的个数
 * @param space: 每一遍显示的间隔
 * @param mode: 0=反色显示, 1=正常显示
 * @note 实现汉字从右向左的滚动效果
 */
void OLED_ScrollDisplay(u8 num, u8 space, u8 mode)
{
	u8 i, n, t = 0, m = 0, r;
	while(1) {
		if(m == 0) {
			// 在屏幕右侧缓冲区写入新汉字
			OLED_ShowChinese(128, 24, t, 16, mode);
			t++;
		}
		
		// 所有汉字显示完成后延时
		if(t == num) {
			for(r = 0; r < 16 * space; r++) {
				// 左移整个屏幕内容
				for(i = 1; i < 144; i++) {
					for(n = 0; n < 8; n++) {
						OLED_GRAM[i-1][n] = OLED_GRAM[i][n];
					}
				}
				OLED_Refresh();
			}
			t = 0; // 重置汉字索引
		}
		
		m++;
		if(m == 16) m = 0; // 每16次刷新换一个汉字
		
		// 左移整个屏幕内容
		for(i = 1; i < 144; i++) {
			for(n = 0; n < 8; n++) {
				OLED_GRAM[i-1][n] = OLED_GRAM[i][n];
			}
		}
		OLED_Refresh(); // 刷新显示
	}
}

/**
 * @brief 显示图片
 * @param x,y: 起点坐标
 * @param sizex,sizey: 图片尺寸
 * @param BMP: 图片数据数组
 * @param mode: 0=反色显示, 1=正常显示
 * @note 图片数据需为垂直方向8像素对齐的位图
 */
void OLED_ShowPicture(u8 x, u8 y, u8 sizex, u8 sizey, u8 BMP[], u8 mode)
{
	u16 j = 0;
	u8 i, n, temp, m;
	u8 x0 = x, y0 = y;
	
	// 计算垂直方向页数
	sizey = sizey / 8 + ((sizey % 8) ? 1 : 0);
	
	for(n = 0; n < sizey; n++) {      // 垂直方向页数
		for(i = 0; i < sizex; i++) {  // 水平方向列数
			temp = BMP[j++];      // 获取图片数据
			
			// 处理每个字节的8个位
			for(m = 0; m < 8; m++) {
				if(temp & 0x01) {
					OLED_DrawPoint(x, y, mode);
				} else {
					OLED_DrawPoint(x, y, !mode);
				}
				temp >>= 1; // 处理下一位
				y++;       // Y坐标下移
			}
			x++; // X坐标右移
			
			// 列边界检查
			if((x - x0) == sizex) {
				x = x0;      // X回起始位置
				y0 += 8;     // Y下移8像素
			}
			y = y0; // Y坐标复位
		}
	}
	OLED_Refresh(); // 刷新显示
}

/**
 * @brief OLED初始化
 * @note 配置GPIO并发送初始化命令序列
 */
void OLED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
 	
	// 使能GPIO时钟
	RCC_APB2PeriphClockCmd(OLED_SCL_GPIO_CLK | OLED_SDA_GPIO_CLK, ENABLE);
	
	// 配置SCL引脚
	GPIO_InitStructure.GPIO_Pin = OLED_SCL_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; // 开漏输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(OLED_SCL_PROT, &GPIO_InitStructure);
	GPIO_SetBits(OLED_SCL_PROT, OLED_SCL_PIN); // 初始高电平
	
	// 配置SDA引脚
	GPIO_InitStructure.GPIO_Pin = OLED_SDA_PIN;
	GPIO_Init(OLED_SDA_PROT, &GPIO_InitStructure);
	GPIO_SetBits(OLED_SDA_PROT, OLED_SDA_PIN); // 初始高电平

	delay_ms(200); // 等待OLED上电稳定
	
	// OLED初始化命令序列
	OLED_WR_Byte(0xAE, OLED_CMD); // 关闭显示
	OLED_WR_Byte(0x00, OLED_CMD); // 设置列地址低4位
	OLED_WR_Byte(0x10, OLED_CMD); // 设置列地址高4位
	OLED_WR_Byte(0x40, OLED_CMD); // 设置起始行地址(0x00~0x3F)
	OLED_WR_Byte(0x81, OLED_CMD); // 对比度设置命令
	OLED_WR_Byte(0xCF, OLED_CMD); // 对比度值(0-255)
	OLED_WR_Byte(0xA1, OLED_CMD); // 正常段重映射(SEG0-SEG127)
	OLED_WR_Byte(0xC8, OLED_CMD); // 正常扫描方向(COM0-COM63)
	OLED_WR_Byte(0xA6, OLED_CMD); // 正常显示模式
	OLED_WR_Byte(0xA8, OLED_CMD); // 设置驱动路数(1-64)
	OLED_WR_Byte(0x3f, OLED_CMD); // 1/64占空比
	OLED_WR_Byte(0xD3, OLED_CMD); // 设置显示偏移
	OLED_WR_Byte(0x00, OLED_CMD); // 无偏移
	OLED_WR_Byte(0xd5, OLED_CMD); // 设置显示时钟分频
	OLED_WR_Byte(0x80, OLED_CMD); // 设置时钟为100帧/秒
	OLED_WR_Byte(0xD9, OLED_CMD); // 设置预充电周期
	OLED_WR_Byte(0xF1, OLED_CMD); // 预充电15时钟，放电1时钟
	OLED_WR_Byte(0xDA, OLED_CMD); // 设置COM引脚配置
	OLED_WR_Byte(0x12, OLED_CMD); // 备用配置
	OLED_WR_Byte(0xDB, OLED_CMD); // 设置VCOMH电压
	OLED_WR_Byte(0x30, OLED_CMD); // VCOMH电压等级
	OLED_WR_Byte(0x20, OLED_CMD); // 设置页寻址模式
	OLED_WR_Byte(0x02, OLED_CMD); // 页寻址模式
	OLED_WR_Byte(0x8D, OLED_CMD); // 电荷泵设置命令
	OLED_WR_Byte(0x14, OLED_CMD); // 开启电荷泵
	
	OLED_Clear(); // 清屏
	OLED_WR_Byte(0xAF, OLED_CMD); // 开启显示
}
