#include "key.h"

/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\key.c
*              .\Drivers\BSP\Inc\key.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-10-13
* @brief     ：按键驱动配置代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**********************************************************
* @funcName ：KEY_Init
* @brief    ：对KEY对应的GPIO口进行初始化设置
* @param    ：void
* @retval   ：void
* @details  ：
*            	KEY1     PC3
							KEY2		 PC2
							KEY3		 PC1
*                                 -------------输出模式
* @fn       ：KE3抢占优先级5，响应优先级0
************************************************************/
void MY_KEY_Init(void)
{
	GPIO_InitTypeDef KEY_GPIO_Handle = {0};										/* GPIOx配置结构体 */
	
	/* 时钟使能   GPIOA */
	__HAL_RCC_GPIOC_CLK_ENABLE();														  /* 使能PC端口时钟 */
	
	/* KEY1配置 PC3 */
	KEY_GPIO_Handle.Pin  = KEY1_Pin;													/* PC3 端口配置 */
	KEY_GPIO_Handle.Mode = GPIO_MODE_INPUT;										/* 输入模式 */
	KEY_GPIO_Handle.Pull = GPIO_NOPULL;												/* 浮空输入模式 */
	HAL_GPIO_Init(KEY1_GPIO_Port, &KEY_GPIO_Handle);					/* 根据设定参数初始化PC3 */
	
	/* KEY2配置 PC2 */
	KEY_GPIO_Handle.Pin  = KEY2_Pin;													/* PC2 端口配置 */
	KEY_GPIO_Handle.Mode = GPIO_MODE_INPUT;										/* 输入模式 */
	KEY_GPIO_Handle.Pull = GPIO_NOPULL;												/* 浮空输入模式 */
	HAL_GPIO_Init(KEY2_GPIO_Port, &KEY_GPIO_Handle);					/* 根据设定参数初始化PC2 */
	
	/* KEY3配置 PC1 */
	KEY_GPIO_Handle.Pin  = KEY3_Pin;													/* PC1 端口配置 */
	KEY_GPIO_Handle.Mode = GPIO_MODE_INPUT;										/* 输入模式 */
	KEY_GPIO_Handle.Pull = GPIO_NOPULL;												/* 浮空输入模式 */
	HAL_GPIO_Init(KEY3_GPIO_Port, &KEY_GPIO_Handle);					/* 根据设定参数初始化PC1 */
	
	/* NVIC配置 */
//HAL_NVIC_SetPriority(EXTI1_IRQn, 5, 0);										/* 抢占优先级=5，子优先级=0 */
//HAL_NVIC_EnableIRQ(EXTI1_IRQn);														/* IRQ通道使能 */
}



/**********************************************************
* @funcName ：KEY3_IRQHandler
* @brief    ：KEY3的外部中断服务函数
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
//void KEY3_IRQHandler(void)
//{
//	HAL_GPIO_EXTI_IRQHandler(KEY3_Pin);												/* 调用中断处理公用函数 清除KEY3所在中断线的标志 */
//	__HAL_GPIO_EXTI_CLEAR_IT(KEY3_Pin);												/* HAL库默认先清中断再处理回调，退出时再清一次 */
//}



/**********************************************************
* @funcName ：KEY_Scan
* @brief    ：按键扫描函数(状态机,非阻塞)
* @param    ：void
* @retval   ：uint8_t
							0 = 无按键，1 = KEY1，2 = KEY2，3 = KEY3
* @details  ：
							KEY1、KEY2、KEY3 按下低电平，高电平
* @fn       ：每 5ms 调用一次
************************************************************/
uint8_t KEY_Scan(void)
{
	static key_state_t state = KEY_IDLE;						/* 记录当前状态 初始状态为空闲状态 */
	static uint8_t debounce_cnt = 0;								/* 连续检测到按下的次数，用来消抖 */
	uint8_t temp = 0;																/* 返回值 默认为0(无按键) */

	switch(state){
		/* -------------- 空闲：等待任意按键按下 -------------- */
		case KEY_IDLE:
			if(KEY1 == 0 || KEY2 == 0 || KEY3 == 0){
				debounce_cnt = 1;													/* 检测到按键按下 再++变为2时才确认按下 */
				state = KEY_DEBOUNCE;											/* 进入消抖状态 */
			}
			break;
		
		/* ---------- 消抖：连续两次检测到按下才确认 ---------- */
		case KEY_DEBOUNCE:
			if(KEY1 == 0 || KEY2 == 0 || KEY3 == 0){		/* 再次检测按键是否按下 */
				debounce_cnt ++;													/* 如果还按着 debounce_cnt++ */
				if(debounce_cnt >= 2){										/* 2 * 5ms = 10ms 消抖 */
					if(KEY1 == 0)       temp = 1;						/* 判断具体是哪个按键按下 */
					else if(KEY2 == 0)  temp = 2;
					else if(KEY3 == 0)	temp = 3;
					
					state = KEY_WAIT_RELEASE;								/* 进入等待松开状态 */
				}
			}
			else{
				state = KEY_IDLE;													/* 判断为抖动 返回空闲状态 */
			}
			break;
			
		/* ----------- 等待松手：防止长按重复触发 ----------- */
		case KEY_WAIT_RELEASE:
			if(KEY1 != 0 && KEY2 != 0 && KEY3 != 0){
				state = KEY_IDLE;													/* 按键都松开时 返回空闲状态 */
			}
			break;
	}
	
	return temp;
}


