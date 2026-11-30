#include "bsp_buzzer.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\bsp_buzzer.c
*              .\Drivers\BSP\inc\bsp_buzzer.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-24
* @brief     ：蜂鸣器GPIO及TIM2 PWM底层驱动
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* 蜂鸣器连接PA3,对应TIM2_CH4 */
#define BSP_BUZZER_GPIO_PORT					GPIOA
#define BSP_BUZZER_GPIO_PIN						GPIO_PIN_3

/*
 * 当前工程TIM2时钟为72MHz。
 * 72分频后，计数频率为1MHz。
 */
#define BSP_BUZZER_PRESCALER					(72U - 1U)


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

static TIM_HandleTypeDef BUZZER_TIM_Handle = {0};										/* TIM2配置结构体 */


/**************************************************************************/



/**********************************************************
* @funcName ：BSP_BUZZER_Init
* @brief    ：初始化蜂鸣器GPIO及PWM硬件
* @param    ：void
* @retval   ：void
* @details  ：PA3 -> TIM2_CH4, PWM频率2000Hz
*							初始比较值为0，PA3保持低电平
* @fn       ：
************************************************************/
void BSP_BUZZER_Init(void)
{
	GPIO_InitTypeDef gpio_config   = {0};											/* GPIOA配置结构体 */ 
	TIM_OC_InitTypeDef pwm_config  = {0};											/* TIM2CH4PWM配置结构体 */
	
	/* 时钟使能   GPIOA/AFIO/TIM2 */
	__HAL_RCC_GPIOA_CLK_ENABLE();															/* 使能PA端口时钟 */
	__HAL_RCC_AFIO_CLK_ENABLE();															/* 使能引脚复位时钟 */
	__HAL_RCC_TIM2_CLK_ENABLE();															/* 使能TIM2端口时钟 */
	
	/* 使用TIM2默认映射 */
	__HAL_AFIO_REMAP_TIM2_DISABLE();													/* 通道4位于PA3 */
	
	/* 端口输出数据寄存器配置 PA3输出低电平 */
	HAL_GPIO_WritePin(BSP_BUZZER_GPIO_PORT, BSP_BUZZER_GPIO_PIN, GPIO_PIN_RESET);
	
	/* BUZZER配置 PA3 */
	gpio_config.Pin   = BSP_BUZZER_GPIO_PIN;									/* PA3 端口配置 */
	gpio_config.Mode  = GPIO_MODE_OUTPUT_PP;							  	/* 推挽输出 */
	gpio_config.Pull	= GPIO_NOPULL;													/* 不启用内部上下拉 */
	gpio_config.Speed = GPIO_SPEED_FREQ_LOW;							  	/* IO口速度为低速 */
	HAL_GPIO_Init(BSP_BUZZER_GPIO_PORT, &gpio_config);				/* 根据设定参数初始化PA3 */
	
	/* TIM2初始化设置 */
	BUZZER_TIM_Handle.Instance 							 = TIM2;															/* TIM2寄存器基地址 */
	BUZZER_TIM_Handle.Init.Period						 = BSP_BUZZER_PERIOD_COUNTS - 1U;			/* 重装载值(计数范围0~499) */
	BUZZER_TIM_Handle.Init.Prescaler  			 = BSP_BUZZER_PRESCALER;							/* TIM2时钟72MHz, 分频后为1MHz */
	BUZZER_TIM_Handle.Init.CounterMode 			 = TIM_COUNTERMODE_UP;								/* 计数模式：向上计数 */
	BUZZER_TIM_Handle.Init.ClockDivision  	 = TIM_CLOCKDIVISION_DIV1;						/* 时钟分频因子 */
	BUZZER_TIM_Handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;		/* 关闭自动重载预装载使能 */
	if(HAL_TIM_PWM_Init(&BUZZER_TIM_Handle) != HAL_OK){
		Error_Handler();
	}
	
	/* PWM初始化设置 */
	pwm_config.OCMode 				= TIM_OCMODE_PWM1;							/* PWM1输出比较模式 */
	pwm_config.Pulse 					= 0;														/* 初始高电平占空比0%，蜂鸣器静音 */
	pwm_config.OCPolarity  		= TIM_OCPOLARITY_HIGH;					/* 设置输出比较极性为高 */
	pwm_config.OCFastMode			= TIM_OCFAST_DISABLE;						/*  */
	if(HAL_TIM_PWM_ConfigChannel(&BUZZER_TIM_Handle, &pwm_config, TIM_CHANNEL_4) != HAL_OK){
		Error_Handler();
	}
	
	/* 启动PWM，当比较值为0时 */
	if(HAL_TIM_PWM_Start(&BUZZER_TIM_Handle, TIM_CHANNEL_4) != HAL_OK){
		Error_Handler();
	}
	
	/* PWM准备完成，将PA3切换为定时器复用输出 */
	gpio_config.Mode = GPIO_MODE_AF_PP;
	HAL_GPIO_Init(BSP_BUZZER_GPIO_PORT, &gpio_config);
}



/**********************************************************
* @funcName ：BSP_BUZZER_SetCompare
* @brief    ：设置蜂鸣器PWM比较值
* @param    ：compare --- 比较值，范围0-500
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void BSP_BUZZER_SetCompare(uint16_t compare)
{
	/* 限制比较值不超过一个完整周期的计数次数 */
	if(compare > BSP_BUZZER_PERIOD_COUNTS){
		compare = BSP_BUZZER_PERIOD_COUNTS;
	}
	
	__HAL_TIM_SET_COMPARE(&BUZZER_TIM_Handle, TIM_CHANNEL_4, compare);
}


