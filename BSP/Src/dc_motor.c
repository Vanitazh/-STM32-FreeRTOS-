#include "dc_motor.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_control.c
*              .\Drivers\BSP\inc\app_control.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-02
* @brief     ：直流电机驱动实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 私有变量 */
static TIM_HandleTypeDef DC_TIM_Handle = {0};

/**************************************************************************/



/**********************************************************
* @funcName ：MY_DC_Init
* @brief    ：初始化直流电机控制引脚及PWM
* @param    ：void
* @retval   ：void
* @details  ：
							PB14 -> TIM1_CH2N
							PB15 -> 固定低电平
* @fn       ：
************************************************************/
void MY_DC_Init(void)
{
	GPIO_InitTypeDef DC_GPIO_Handle = {0};										/* GPIOx配置结构体 */
	TIM_OC_InitTypeDef DC_PWM_Config = {0};										/* TIMx配置结构体 */
	
	
	/* 时钟使能			GPIOB/TIM1 */
	__HAL_RCC_GPIOB_CLK_ENABLE();															/* 使能PB端口时钟 */
	__HAL_RCC_TIM1_CLK_ENABLE();															/* 使能TIIM1端口时钟 */
	
	
	
	/* DC1/DC2配置 	PB14/PB15 */
	DC_GPIO_Handle.Pin 		= DC_IN1_Pin | DC_IN2_Pin;					/* PB14/15 端口配置 */
	DC_GPIO_Handle.Mode 	= GPIO_MODE_OUTPUT_PP;							/* 推挽输出 */
	DC_GPIO_Handle.Pull 	= GPIO_NOPULL;											/* 不启用内部上下拉 */
	DC_GPIO_Handle.Speed  = GPIO_SPEED_FREQ_HIGH;							/* IO口速度为高速 */
	HAL_GPIO_Init(GPIOB, &DC_GPIO_Handle);										/* 初始化PB14和PB15 */
	
	/* 端口输出数据寄存器配置   DC1/DC2的初始状态 */
	HAL_GPIO_WritePin(GPIOB,
										DC_IN1_Pin | DC_IN2_Pin,
										GPIO_PIN_RESET);												/* DC1/DC2为低电平 */
	
	
	
	/* TIM1初始化设置 */
	DC_TIM_Handle.Instance 							 = TIM1;															/* TIM1寄存器基地址 */
	DC_TIM_Handle.Init.Period						 = 100 - 1;														/* 重装载值(计数范围0~99) */
	DC_TIM_Handle.Init.Prescaler  			 = 36 - 1;														/* TIM1时钟72MHz, 分频后为2MHz */
	DC_TIM_Handle.Init.CounterMode 			 = TIM_COUNTERMODE_UP;								/* 计数模式：向上计数 */
	DC_TIM_Handle.Init.ClockDivision  	 = TIM_CLOCKDIVISION_DIV1;						/* 时钟分频因子 */
	DC_TIM_Handle.Init.RepetitionCounter = 0;																	/* 重复计数器寄存器的值 */
	DC_TIM_Handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;		/* 关闭自动重载预装载使能 */
	if(HAL_TIM_PWM_Init(&DC_TIM_Handle) != HAL_OK)
		Error_Handler();
	
	
		
	/* PWM初始化设置 */
	DC_PWM_Config.OCMode 				= TIM_OCMODE_PWM1;							/* PWM1输出比较模式 */
	DC_PWM_Config.Pulse 				= 0;														/* 初始占空比0%，电机不运行 */
	DC_PWM_Config.OCPolarity  	= TIM_OCPOLARITY_HIGH;					/* 设置输出比较极性为高 */
	/* 
	 *PB14是CH2N互补输出。
	 *仅启用CH2N，使用HIGH极性，使高电平占空比随比较值增大。
	 */
	DC_PWM_Config.OCNPolarity 	= TIM_OCNPOLARITY_HIGH;
	
	DC_PWM_Config.OCFastMode  	= TIM_OCFAST_DISABLE;						/* 失能输出比较快速模式 */
	DC_PWM_Config.OCIdleState   = TIM_OCIDLESTATE_RESET;				/* 空闲状态下OC1关闭输出 */
	DC_PWM_Config.OCNIdleState  = TIM_OCNIDLESTATE_RESET;				/* 空闲状态下OC1N关闭输出 */
	
	if(HAL_TIM_PWM_ConfigChannel(&DC_TIM_Handle, &DC_PWM_Config, TIM_CHANNEL_2) != HAL_OK)
		Error_Handler();
	
	
	
	/* 启动互补PWM */
	if(HAL_TIMEx_PWMN_Start(&DC_TIM_Handle, TIM_CHANNEL_2) != HAL_OK)
		Error_Handler();
	
	/*
	 *定时器已在0%占空比下运行，
	 *再把PB14交给定时器控制。
	 *PB15继续保持普通输出低电平。
	 */
	DC_GPIO_Handle.Pin  = DC_IN1_Pin;
	DC_GPIO_Handle.Mode = GPIO_MODE_AF_PP;
	HAL_GPIO_Init(DC_IN1_GPIO_Port, &DC_GPIO_Handle);
}



/**********************************************************
* @funcName ：MY_DC_SetDuty
* @brief    ：设置电机PWM占空比
* @param    ：duty --- 占空比范围0~100
* @retval   ：void
* @details  ：
							PB14 -> TIM1_CH2N
							PB15 -> 固定低电平
* @fn       ：
************************************************************/
void MY_DC_SetDuty(uint8_t duty)
{
	/* 防止传入超过范围的数值 */
	if(duty > 100){
		duty = 100;
	}
	
	/* 本阶段只运行一个方向 */
	HAL_GPIO_WritePin(DC_IN2_GPIO_Port, DC_IN2_Pin, GPIO_PIN_RESET);
	
	/* 通过HAL宏修改通道2的比较值 */
	__HAL_TIM_SET_COMPARE(&DC_TIM_Handle, TIM_CHANNEL_2, duty);
}


