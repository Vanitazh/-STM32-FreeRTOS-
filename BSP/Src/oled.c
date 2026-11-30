#include "oled.h"
#include "bsp_spi.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\oled.c
*              .\Drivers\BSP\inc\oled.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-10
* @brief     ：SPI3点亮0LED实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* OLED控制引脚 */
#define OLED_GPIO_PORT					GPIOB									/* DC和RES所在端口 */
#define OLED_DC_PIN							GPIO_PIN_4						/* PB4: 命令/数据选择 */
#define OLED_RES_PIN						GPIO_PIN_8						/* PB8: 复位、低电平有效 */

/* OLED显示参数 按128*64面板配置，本阶段通过显示效果验证 */
#define OLED_WIDTH							128U									/* 可见宽度，单位：像素 */
#define OLED_PAGE_COUNT					8U										/* 共8页，每页对应8行 */

/* 
 * SH1106内部显示RAM为132列。
 * 常见128列面板的可见区域从RAM第2列开始
 */
 #define OLED_COLUMN_OFFSET			2U										/* 可见区域的RAM起始列 */
 
 /* 字符显示参数 */
 #define OLED_GLYPH_WIDTH				5U										/* 字符图案宽度：5列 */
 #define OLED_CHAR_WIDTH				6U										/* 加上1列间隔后的字符宽度 */

/* 字模记录数量：数组总大小 / 一条记录的大小 */
#define OLED_FONT_COUNT			  	(sizeof(OLED_FontTable) / sizeof(OLED_FontTable[0]))


/**************************************************************************/



/**************************************************************************/
/* 结构体定义 */

/* 一条字模记录：字符编码和对应的5列像素数据 */
typedef struct
{
	char character;															/* 对应字符 */
	uint8_t columns[OLED_GLYPH_WIDTH];					/* 从左到右的5列像素 */
}oled_font_t;


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

/*
 * 每个字节表示竖直方向的8个像素。
 * 当前字模使用其中7位绘制字符，留出垂直间隔。
 *
 * 支持：
 * 空格、数字、大写字母、冒号、小数点、减号、百分号、问号。
 * 不支持的字符用问号代替。
 */
static const oled_font_t OLED_FontTable[] =
{
	{' ', {0x00, 0x00, 0x00, 0x00, 0x00}}, /* 空格 */

	{'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
	{'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
	{'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
	{'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
	{'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
	{'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
	{'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
	{'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
	{'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
	{'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},

	{'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}},
	{'B', {0x7F, 0x49, 0x49, 0x49, 0x36}},
	{'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
	{'D', {0x7F, 0x41, 0x41, 0x22, 0x1C}},
	{'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
	{'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
	{'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}},
	{'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}},
	{'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
	{'J', {0x20, 0x40, 0x41, 0x3F, 0x01}},
	{'K', {0x7F, 0x08, 0x14, 0x22, 0x41}},
	{'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
	{'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}},
	{'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}},
	{'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
	{'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
	{'Q', {0x3E, 0x41, 0x51, 0x21, 0x5E}},
	{'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
	{'S', {0x46, 0x49, 0x49, 0x49, 0x31}},
	{'T', {0x01, 0x01, 0x7F, 0x01, 0x01}},
	{'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}},
	{'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}},
	{'W', {0x3F, 0x40, 0x38, 0x40, 0x3F}},
	{'X', {0x63, 0x14, 0x08, 0x14, 0x63}},
	{'Y', {0x07, 0x08, 0x70, 0x08, 0x07}},
	{'Z', {0x61, 0x51, 0x49, 0x45, 0x43}},

	{':', {0x00, 0x36, 0x36, 0x00, 0x00}}, /* 冒号 */
	{'.', {0x00, 0x60, 0x60, 0x00, 0x00}}, /* 小数点 */
	{'-', {0x08, 0x08, 0x08, 0x08, 0x08}}, /* 减号 */
	{'%', {0x23, 0x13, 0x08, 0x64, 0x62}}, /* 百分号 */

	/* 最后一条作为找不到字符时的替代字模 */
	{'?', {0x02, 0x01, 0x51, 0x09, 0x06}}
};


/**************************************************************************/



/**********************************************************
* @funcName ：MY_OLED_WriteCommand
* @brief    ：向OLED发送一个命令字节
* @param    ：command 					--- 命令字节
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
static HAL_StatusTypeDef MY_OLED_WriteCommand(uint8_t command)
{
	/* DC拉低，后续字节按命令处理 */
	HAL_GPIO_WritePin(OLED_GPIO_PORT, OLED_DC_PIN, GPIO_PIN_RESET);
	
	return MY_SPI3_Transmit(&command, 1);
}



/**********************************************************
* @funcName ：MY_OLED_WriteData
* @brief    ：向OLED发送一段显示数据
* @param    ：data 							--- 显示数据的首地址
*							size 							--- 要发送的字节数
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
static HAL_StatusTypeDef MY_OLED_WriteData(const uint8_t *data, uint16_t size)
{
	/* DC拉高，后续字节按显示数据处理 */
	HAL_GPIO_WritePin(OLED_GPIO_PORT, OLED_DC_PIN, GPIO_PIN_SET);
	
	return MY_SPI3_Transmit(data, size);
} 



/**********************************************************
* @funcName ：MY_OLED_Fill
* @brief    ：用指定字节填充整个可见屏幕
* @param    ：pattern --- 每个显示RAM字节的填充值
*							0x00 		--- 全灭
*							0xFF		--- 全亮
*							0xAA		--- 交替水平条纹
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_OLED_Fill(uint8_t pattern)
{
	uint8_t page;																/* 当前页号：0-7 */
	uint16_t column;														/* 当前列号：0-127 */
	uint8_t page_buffer[OLED_WIDTH];						/* 一页显示数据，共128字节 */
	HAL_StatusTypeDef status;										/* 保存每次通信的返回状态 */
	
	/* 准备一项填充数据 */
	for(column = 0; column < OLED_WIDTH; column++){
		page_buffer[column] = pattern;
	}
	
	for(page = 0; page < OLED_WIDTH; page++){
		/* 设置页地址，0xB0-0xB7分别对应第0-7页 */
		status = MY_OLED_WriteCommand((uint8_t)(0xB0U | page));
		
		if(status != HAL_OK){
			return status;
		}
		
		/* 设置起始列地址的低4位 */
		status = MY_OLED_WriteCommand((uint8_t)(OLED_COLUMN_OFFSET & 0x0FU));
		
		if(status != HAL_OK){
			return status;
		}
		
		/* 设置起始列地址的高4位 */
		status = MY_OLED_WriteCommand((uint8_t)(0x10U | (OLED_COLUMN_OFFSET >> 4)));
		
		if(status != HAL_OK){
			return status;
		}
		
		/* 连续发送本页的128列数据 */
		status = MY_OLED_WriteData(page_buffer, OLED_WIDTH);
		
		if(status != HAL_OK){
			return status;
		}
	}
	
	return HAL_OK;
}



/**********************************************************
* @funcName ：MY_OLED_Clear
* @brief    ：清除整个可见屏幕
* @param    ：void
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_OLED_Clear(void)
{
	return MY_OLED_Fill(0x00);
}



/**********************************************************
* @funcName ：MY_OLED_Init
* @brief    ：初始化OLED控制引脚和SH1106显示控制器
* @param    ：void
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：必须先调用MY_SPI3_Init
*							本阶段在FreeRTOS调用器启动前调用
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_OLED_Init(void)
{
	/* GPIO初始化参数：用于配置PB4和PB8 */
	GPIO_InitTypeDef OLED_GPIO_Config = {0};									/* DC和RES引脚配置 */
	
	uint16_t command_index;																		/* 初始化命令数组的下标 */
	HAL_StatusTypeDef status;																	/* 保存通信返回状态 */
	
	/*
	 * 初始化命令表：
	 * 同一行的两个字节通常分别为命令及其参数。
	 * 整个数组发送期间，DC均为低电平。
	 */
	static const uint8_t init_commands[] =
	{
		0xAE,        /* 关闭显示，开始配置 */

    0xD5, 0x80,  /* 设置显示时钟分频和振荡频率 */
    0xA8, 0x3F,  /* 设置复用比：64行 */
    0xD3, 0x00,  /* 设置垂直显示偏移：0 */
    0x40,        /* 设置显示起始行为0 */

    0xA1,        /* 设置列映射方向 */
    0xC8,        /* 设置行扫描方向 */
    0xDA, 0x12,  /* 设置COM引脚布局 */

    0x81, 0x50,  /* 设置对比度，先使用0x50 */
    0xD9, 0x22,  /* 设置预充电周期 */
    0xDB, 0x35,  /* 设置VCOM取消选择电平 */

    0xAD, 0x8B,  /* 开启SH1106内部DC-DC升压电路 */

    0xA4,        /* 按显示RAM内容显示 */
    0xA6         /* 正常显示：数据位1亮、0灭 */
	};
	
	
	/****************    配置控制引脚    ****************/
	
	/* 时钟使能			GPIOB */
	__HAL_RCC_GPIOB_CLK_ENABLE();												/* 使能GPIOB端口时钟 */
	
	/* 预先设置初始电平：DC低电平，RES高电平 */
	HAL_GPIO_WritePin(OLED_GPIO_PORT, OLED_DC_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(OLED_GPIO_PORT, OLED_RES_PIN, GPIO_PIN_SET);
	
	/* OLED引脚配置 	PB4/PB8 */
	OLED_GPIO_Config.Pin 		= OLED_DC_PIN | OLED_RES_PIN;				/* PB4/8端口配置 */
	OLED_GPIO_Config.Mode 	= GPIO_MODE_OUTPUT_PP;							/* 推挽输出 */
	OLED_GPIO_Config.Pull 	= GPIO_NOPULL;											/* 不启用内部上下拉 */
	OLED_GPIO_Config.Speed  = GPIO_SPEED_FREQ_HIGH;							/* IO口速度为高速 */
	HAL_GPIO_Init(OLED_GPIO_PORT, &OLED_GPIO_Config);						/* 初始化PB4和PB8 */
	
	
	/****************    屏幕硬件复位    ****************/
	
	/* 等待屏幕供电稳定，单位：ms */
	HAL_Delay(100);
	
	/* 拉低RES，保持10ms */
	HAL_GPIO_WritePin(OLED_GPIO_PORT, OLED_RES_PIN, GPIO_PIN_RESET);
	
	HAL_Delay(10);
	
	/* 释放复位，等待10ms */
	HAL_GPIO_WritePin(OLED_GPIO_PORT, OLED_RES_PIN, GPIO_PIN_SET);
	
	HAL_Delay(10);
	
	
	/****************    发送初始化命令    ****************/
	for(command_index = 0; command_index < sizeof(init_commands); command_index++){
		status = MY_OLED_WriteCommand(init_commands[command_index]);
		
		if(status != HAL_OK){
			return status;
		}
	}
	
	/* 开屏前清除可见区域内容 */
	status = MY_OLED_Clear();
	
	if(status != HAL_OK){
			return status;
	}
	
	/* 开启显示 */
	status = MY_OLED_WriteCommand(0xAF);
	
	if(status != HAL_OK){
			return status;
	}
	
	/* 给显示电路留出启动时间，单位：ms */
	HAL_Delay(100);
	
	return HAL_OK;
}



/**********************************************************
* @funcName ：MY_OLED_SetPosition
* @brief    ：设置后续显示数据的写入位置
* @param    ：x									--- 可见区域横坐标，单位：像素
*							page							--- 页号，范围0-7
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
static HAL_StatusTypeDef MY_OLED_SetPosition(uint8_t x, uint8_t page)
{
	uint8_t ram_column;										/* 加上偏移后的控制器RAM列地址 */
	HAL_StatusTypeDef	status;							/* 保存命令发送结果 */
	
	/* 检查位置是否超出屏幕范围 */
	if((x > OLED_WIDTH) || (page >= OLED_PAGE_COUNT)){
		return HAL_ERROR;
	}
	
	/* 可见坐标转换为SH1106内部RAM列地址 */
	ram_column = (uint8_t)(x + OLED_COLUMN_OFFSET);
	
	/* 设置页地址 */
	status = MY_OLED_WriteCommand((uint8_t)(0xB0U | page));
	
	if(status != HAL_OK){
		return status;
	}
	
	/* 设置列地址低4位 */
	status = MY_OLED_WriteCommand((uint8_t)(ram_column & 0x0FU));
	
	if(status != HAL_OK){
		return status;
	}
	
	/* 设置列地址高8位 */
	return MY_OLED_WriteCommand((uint8_t)(0x10U | (ram_column >> 4)));
}



/**********************************************************
* @funcName ：MY_OLED_ShowChar
* @brief    ：在指定位置显示一个6x8字符
* @param    ：x									--- 起始横坐标，单位：像素
*							page							--- 页号，范围0-7
*							character					---	要显示的字符
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
static HAL_StatusTypeDef MY_OLED_ShowChar(uint8_t x, uint8_t page, char character)
{
	uint16_t font_index;										/* 查找字模时使用的下标 */
	uint8_t column_index;										/* 复制字模时使用的下标 */
	
	uint8_t character_buffer[OLED_CHAR_WIDTH] = {0};					/* 字符发送缓冲区：前5字节为图像，最后1字节为空白 */
	
	const uint8_t *glyph;										/* 指向找到的5列字模数据，函数不修改字模 */
	
	HAL_StatusTypeDef status;								/* 保存发送状态 */
	
	/* 确保整个6列宽的字符都能放进屏幕 */
	if((page >= OLED_PAGE_COUNT) || ((uint16_t)x + OLED_CHAR_WIDTH > OLED_WIDTH)){
		return HAL_ERROR;
	}
	
	/* 默认使用最后一条，也就是问号字模 */
	glyph = OLED_FontTable[OLED_FONT_COUNT - 1U].columns;
	
	/* 根据字符编码查找对应字模 */
	for(font_index = 0; font_index < OLED_FONT_COUNT; font_index++){
		if(OLED_FontTable[font_index].character == character){
			glyph = OLED_FontTable[font_index].columns;
			break;
		}
	}
	
	/* 将5列字符图案复制到发送缓冲区 */
	for(column_index = 0; column_index < OLED_GLYPH_WIDTH; column_index++){
		character_buffer[column_index] = glyph[column_index];
	}
	
	/*
	 * character_buffer[5]保持初始化时的0。
	 * 这一列全部熄灭，作为两个字符之间的间隔。
	 */
	status = MY_OLED_SetPosition(x, page);
	
	if(status != HAL_OK){
		return status;
	}
	
	/* 一次性发送6列，包括5列图案和1列空白 */
	return MY_OLED_WriteData(character_buffer, OLED_CHAR_WIDTH);
}



/**********************************************************
* @funcName ：MY_OLED_ShowString
* @brief    ：从指定位置依次显示字符串
* @param    ：x									--- 起始横坐标，单位：像素
*							page							--- 页号，范围0-7
*							text							---	以'\0'结尾的字符串
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：每个字符宽6像素
*							当前不自动换行，超出右边界时返回HAL_ERROR
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_OLED_ShowString(uint8_t x, uint8_t page, const char *text)
{
	uint16_t current_x = x;							/* 当前字符的横坐标，单位：像素 */
	HAL_StatusTypeDef status;						/* 保存当前字符显示状态 */
	
	if((text == NULL) || (page >= OLED_PAGE_COUNT) || (x >= OLED_WIDTH)){
		return HAL_ERROR;
	}
	
	/* 遇到字符串结束符'\0'时停止 */
	while(*text != '\0'){
		/* 判断剩余空间是否可以放下一个完整字符 */
		if((current_x + OLED_CHAR_WIDTH) > OLED_WIDTH){
			return HAL_ERROR;
		}
		
		status = MY_OLED_ShowChar((uint8_t)current_x, page, *text);
		
		if(status != HAL_OK){
			return status;
		}
		
		current_x += OLED_CHAR_WIDTH;				/* 下一个字符向右移动6像素 */
		text++;															/* 指向字符串的下一个字符 */
	}
	
	return HAL_OK;
}


