#include "bsp_spi.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_control.c
*              .\Drivers\BSP\inc\app_control.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-10
* @brief     ：SPI3初始化和数据发送接口实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* SPI3使用的GPIO端口 */
#define BSP_SPI3_GPIO_PORT				GPIOB

/* SPI3引脚定义 */
#define BSP_SPI3_SCK_PIN					GPIO_PIN_3	/* PB3：串行时钟输出 */
#define BSP_SPI3_MOSI_PIN					GPIO_PIN_5	/* PB5: 主机数据输出 */

/* 单次发送调用的超时参数，单位：ms */
#define BSP_SPI3_TIMEOUT_MS				100U


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

/* SPI3句柄：
 * 保存SPI3的外设地址、初始化参数和HAL运行状态。
 * static表示只允许当前源文件直接访问。
 */
static SPI_HandleTypeDef SPI3_Handle = {0};


/**************************************************************************/



/**********************************************************
* @funcName ：MY_SPI3_Init
* @brief    ：初始化SPI3及其GPIO
* @param    ：void
* @retval   ：void
* @details  ：PB3  -> SPI3_SCK
*							PB5  -> SPI3_MOSI
*							主机模式、8位数据、高位先发
*							时钟空闲低电平、第一个边沿采样
* @fn       ：
************************************************************/
void MY_SPI3_Init(void)
{
	/* GPIO初始化参数：用于配置PB3和PB5 */
	GPIO_InitTypeDef SPI_GPIO_Config = {0};										/* SPI的GPIO端口配置 */
	
	
	
	/* 时钟使能			GPIOB/AFIO/SPI3 */
	__HAL_RCC_GPIOB_CLK_ENABLE();															/* 使能GPIOB端口时钟 */
	__HAL_RCC_AFIO_CLK_ENABLE();															/* 使能引脚复位控制时钟 */
	__HAL_RCC_SPI3_CLK_ENABLE();															/* 使能SPI3外设时钟 */
	
	/* 
	 * 关闭JTAG，释放PB3、PB4。
	 * 保留PA13、PA14的SWD功能，继续使用J-Link下载调试
	 */
	__HAL_AFIO_REMAP_SWJ_NOJTAG();
	
	
	
	/* SPI3引脚配置 	PB3/PB5 */
	SPI_GPIO_Config.Pin 	= BSP_SPI3_SCK_PIN | BSP_SPI3_MOSI_PIN;				/* PB3/5端口配置 */
	SPI_GPIO_Config.Mode  = GPIO_MODE_AF_PP;														/* AF复用推挽输出 */
	SPI_GPIO_Config.Pull	= GPIO_NOPULL;																/* 不启用内部上下拉 */
	SPI_GPIO_Config.Speed = GPIO_SPEED_FREQ_HIGH;												/* IO口速度为高速 */
	HAL_GPIO_Init(GPIOB, &SPI_GPIO_Config);															/* 初始化PB3和PB5 */
	
	
	
	/* SPI3初始化设置 */
	SPI3_Handle.Instance 								= SPI3;													/* 配置SPI3外设参数 */
	SPI3_Handle.Init.Mode 							= SPI_MODE_MASTER;							/* 配置SPI3为主机模式，产生通信时钟 */
	SPI3_Handle.Init.Direction 					= SPI_DIRECTION_1LINE;					/* 单数据线模式 */
	SPI3_Handle.Init.DataSize 					= SPI_DATASIZE_8BIT;						/* 数据单位为8位，1字节 */
	SPI3_Handle.Init.CLKPolarity 				= SPI_POLARITY_LOW;							/* 时钟空闲时为低电平 */
	SPI3_Handle.Init.CLKPhase 					= SPI_PHASE_1EDGE;							/* 上升沿采样 */
	SPI3_Handle.Init.NSS 								= SPI_NSS_SOFT;									/* 软件管理内部NSS */
	SPI3_Handle.Init.BaudRatePrescaler  = SPI_BAUDRATEPRESCALER_32;			/* 当前时钟为32MHz */
	SPI3_Handle.Init.FirstBit 					= SPI_FIRSTBIT_MSB;							/* 发送一个字节的最高位bit7 */
	SPI3_Handle.Init.TIMode 						= SPI_TIMODE_DISABLE;						/* 不使用TI模式 */
	SPI3_Handle.Init.CRCCalculation 		= SPI_CRCCALCULATION_DISABLE;		/* 不启用SPI硬件CRC计算 */
	SPI3_Handle.Init.CRCPolynomial 			= 7;														/* CRC多项式参数：当前CRC关闭 */
	if(HAL_SPI_Init(&SPI3_Handle) != HAL_OK)														/* 初始化SPI3 */
		Error_Handler();
}



/**********************************************************
* @funcName ：MY_SPI3_Transmit
* @brief    ：通过SPI3发送一段数据
* @param    ：data 							--- 待发送数据的首地址
*							size 							--- 要发送的字节数
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：调用前必须先完成SPI3初始化
*							本阶段使用轮询的方式发送，不启用中断和DMA
* @fn       ：
************************************************************/
HAL_StatusTypeDef	MY_SPI3_Transmit(const uint8_t *data, uint16_t size)
{
	/* 不允许空指针或长度为0的数据 */
	if((data == NULL) || (size == 0)){
		return HAL_ERROR;
	}
	
	return HAL_SPI_Transmit(&SPI3_Handle, data, size, BSP_SPI3_TIMEOUT_MS);
}


