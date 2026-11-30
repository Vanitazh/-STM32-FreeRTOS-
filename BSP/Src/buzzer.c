#include "buzzer.h"
#include "bsp_buzzer.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\buzzer.c
*              .\Drivers\BSP\inc\buzzer.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-24
* @brief     ：异常警报功能实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/*
 * 蜂鸣器发声时使用比较值50.
 * 周期计数为500，因此高电平占空比为10%
 */
#define BUZZER_SOUND_COMPARE					50U

/* 关闭声音比较值0，使PA3保持低电平 */
#define BUZZER_SILENT_COMPARE					0U


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */


/**************************************************************************/



/**********************************************************
* @funcName ：MY_BUZZER_Init
* @brief    ：初始化蜂鸣器，初始关闭声音
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void MY_BUZZER_Init(void)
{
	/* 具体GPIO及定时器配置交给底层完成 */
	BSP_BUZZER_Init();
	
	/* 明确设置初始关闭状态 */
	MY_BUZZER_Off();
}



/**********************************************************
* @funcName ：MY_BUZZER_On
* @brief    ：开启固定频率的蜂鸣器声音
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void MY_BUZZER_On(void)
{
	BSP_BUZZER_SetCompare(BUZZER_SOUND_COMPARE);
}



/**********************************************************
* @funcName ：MY_BUZZER_Off
* @brief    ：关闭声音，使PA3保持低电平
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void MY_BUZZER_Off(void)
{
	BSP_BUZZER_SetCompare(BUZZER_SILENT_COMPARE);
}


