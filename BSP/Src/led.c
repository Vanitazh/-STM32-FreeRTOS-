#include "led.h"

/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\led.c
*              .\Drivers\BSP\Inc\led.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-10-13
* @brief     ：LED灯驱动配置代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**********************************************************
* @funcName ：MY_LED_Init
* @brief    ：对LED对应的GPIO口进行初始化设置
* @param    ：void
* @retval   ：void
* @details  ：
*            LED1     PA6
*            LED2     PA5
*						 LED3			PA4
*            高电平灭，低电平亮-----输出模式
* @fn       ：
************************************************************/
void MY_LED_Init(void)
{
	GPIO_InitTypeDef LED_GPIO_Handle = {0};										  /* GPIOx配置结构体 */
	
	/* 时钟使能   GPIOA */
	__HAL_RCC_GPIOA_CLK_ENABLE();															  /* 使能PA端口时钟 */
	
	/* 端口输出数据寄存器配置   LED灯的初始状态 */
	HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);  /* LED1输出高电平 */
	HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);  /* LED2输出高电平 */
	HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET);  /* LED3输出高电平 */
	
	/* LED1配置 PA6 */
	LED_GPIO_Handle.Pin   = LED1_Pin;											  	  /* PA6 端口配置 */
	LED_GPIO_Handle.Mode  = GPIO_MODE_OUTPUT_PP;							  /* 推挽输出 */
	LED_GPIO_Handle.Speed = GPIO_SPEED_FREQ_LOW;							  /* IO口速度为低速 */
	HAL_GPIO_Init(LED1_GPIO_Port, &LED_GPIO_Handle);						/* 根据设定参数初始化PA6 */
	
	/* LED2配置 PA5 */
	LED_GPIO_Handle.Pin   = LED2_Pin;											  	  /* PA5 端口配置 */
	LED_GPIO_Handle.Mode  = GPIO_MODE_OUTPUT_PP;							  /* 推挽输出 */
	LED_GPIO_Handle.Speed = GPIO_SPEED_FREQ_LOW;							  /* IO口速度为低速 */
	HAL_GPIO_Init(LED2_GPIO_Port, &LED_GPIO_Handle);						/* 根据设定参数初始化PA5 */
	
	/* LED3配置 PA4 */
	LED_GPIO_Handle.Pin   = LED3_Pin;											  	  /* PA4 端口配置 */
	LED_GPIO_Handle.Mode  = GPIO_MODE_OUTPUT_PP;							  /* 推挽输出 */
	LED_GPIO_Handle.Speed = GPIO_SPEED_FREQ_LOW;							  /* IO口速度为低速 */
	HAL_GPIO_Init(LED3_GPIO_Port, &LED_GPIO_Handle);						/* 根据设定参数初始化PA4 */
}


