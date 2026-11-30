#include <stdio.h>
#include "delay.h"
#include "freertos_demo.h"
#include "led.h"
#include "key.h"
#include "app_control.h"
#include "bsp_i2c.h"
#include "gxht3l.h"
#include "app_display.h"
#include "app_settings.h"
#include "app_alarm.h"
#include "dc_motor.h"
#include "app_fault.h"
/* FreeRTOS相关文件 */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\freeRTOS_demo.c
*              .\Drivers\BSP\inc\freeRTOS_demo.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-10-20
* @brief     ：freeRTOS实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* OLED目标刷新间隔，单位：ms */
#define APP_DISPLAY_REFRESH_MS			200U


/* 运行诊断信息输出间隔，单位：ms */
#define APP_DIAG_INTERVAL_MS				10000U


/**************************************************************************/



/**************************************************************************/
/* 全局变量 */

/****************   传感器消息定义   ****************/
/* Task2发送给Task1的一次采集结果 */
typedef struct{
	gxht3l_data_t data;							 /* 温湿度数据 */
	uint8_t valid;									 /* 1: 采集成功，0：采集失败 */
}sensor_message_t;

/* 保存最新一次采集结果的队列句柄 */
static QueueHandle_t SensorQueue_Handler = NULL;

/* 上一次开始刷新屏幕的系统节拍 */
TickType_t last_display_time;

/* 保存显示操作结果 */
HAL_StatusTypeDef display_status;

/* 0: 尚未报告本轮显示错误; 1：已经报告，避免反复打印 */
uint8_t display_error_reported = 0;

/* 最近一次输出诊断信息的系统节拍 */
TickType_t last_diag_time;



/***************    可用栈空间查询    ***************/
/* Task1运行以来最小剩余栈空间，单位：字 */
UBaseType_t task1_stack_free_words;

/* Task2运行以来最小剩余栈空间，单位：字 */
UBaseType_t task2_stack_free_words;

/* FreeRTOS动态内存池当前剩余空间，单位：字节 */
size_t heap_free_bytes;

/* FreeRTOS动态内存池历史最小剩余空间，单位：字节 */
size_t heap_min_free_bytes;

/**************************************************************************/



/**************************************************************************/
/* freeRTOS任务配置 */

/***
* 任务创建任务配置
* 包括: 任务优先级 堆栈大小 任务句柄 创建任务
*/
#define START_PRIO 			1														/* 任务优先级 */
#define START_STK_SIZE  128													/* 任务堆栈大小，字为单位，1字等于4字节 */
TaskHandle_t StartTask_Handler = NULL;							/* 创建任务的句柄 */
static void StartTaskCreate(void* parameter);				/* 创建任务的任务函数名 */

/***
* TASK1任务配置
* 包括: 任务优先级 堆栈大小 任务句柄 创建任务
*/
#define TASK1_PRIO			2														/* 任务优先级 */
#define TASK1_STK_SIZE	256													/* 任务堆栈大小，字为单位，1字等于4字节 */
TaskHandle_t Task1_Handler = NULL;									/* 创建任务的句柄 */
static void Task1(void* parameter);									/* 创建任务的任务函数名 */

/***
* TASK2任务配置
* 包括: 任务优先级 堆栈大小 任务句柄 创建任务
*/
#define TASK2_PRIO			2														/* 任务优先级 */
#define TASK2_STK_SIZE	256													/* 任务堆栈大小，字为单位，1字等于4字节 */
TaskHandle_t Task2_Handler = NULL;									/* 创建任务的句柄 */
static void Task2(void* parameter);									/* 创建任务的任务函数名 */

/**************************************************************************/



/**********************************************************
* @funcName ：freeRTOS_demo
* @brief    ：freeRTOS实验函数
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void freeRTOS_demo(void)
{
	BaseType_t xReturn = pdPASS;	/* 定义一个创建信息返回值 pdPASS: 成功 */
	
	/* 队列长度为1，每个元素是一份完整的传感器信息 */
	SensorQueue_Handler = xQueueCreate(1, sizeof(sensor_message_t));
	if(SensorQueue_Handler == NULL){
		printf("传感器队列创建失败\r\n");
		APP_FatalStop(APP_FAULT_QUEUE_CREATE);
	}
	
	/* 动态创建创建任务的任务 */
	xReturn = xTaskCreate(
											 (TaskFunction_t         )StartTaskCreate,					/* 任务函数 */
											 (const char *   				 )"StartTaskCreate",				/* 任务名称 */
											 (configSTACK_DEPTH_TYPE )START_STK_SIZE,						/* 任务堆栈大小 */
											 (void * 								 )NULL,										  /* 传递给任务函数的参数 */
											 (UBaseType_t						 )START_PRIO,								/* 任务优先级 */
											 (TaskHandle_t * 				 )&StartTask_Handler);			/* 任务句柄 */
	
	if(xReturn == pdPASS){
		printf("StartTaskCreate任务创建成功\r\n");
		vTaskStartScheduler();		/* 启动任务调度器 */
		
		/* 调度器正常启动后不会返回 */
		APP_FatalStop(APP_FAULT_SCHEDULER_START);
	}else{
		printf("StartTaskCreate任务创建失败\r\n");
		APP_FatalStop(APP_FAULT_START_TASK_CREATE);
	}
}



/**********************************************************
* @funcName ：StartTaskCreate
* @brief    ：用于创建任务的任务
* @param    ：void* parameter(传入参数,未用到)
* @retval   ：void
* @details  ：
* @fn       ：
*            这个任务创建函数是专门用来创建任务函数的，我
*        们会把它当任务创建，当它把其他任务创建完成后，我
*        们会我们会把该任务销毁。
************************************************************/
static void StartTaskCreate(void* parameter)
{
	BaseType_t xReturn = pdPASS;	/* 定义一个创建信息返回值 pdPASS: 成功 */
	
	taskENTER_CRITICAL();					/* 批量创建任务，暂不让新任务抢占；创建API本身不要求外层临界区 */
	
	/* 动态创建Task1任务 */
	xReturn = xTaskCreate(
											 (TaskFunction_t         )Task1,									/* 任务函数 */
											 (const char *   				 )"Task1",								/* 任务名称 */
											 (configSTACK_DEPTH_TYPE )TASK1_STK_SIZE,					/* 任务堆栈大小 */
											 (void * 								 )NULL,										/* 传递给任务函数的参数 */
											 (UBaseType_t						 )TASK1_PRIO,							/* 任务优先级 */
											 (TaskHandle_t * 				 )&Task1_Handler);				/* 任务句柄 */
	
	if(xReturn == pdPASS){
		printf("Task1任务创建成功\r\n");
	}
	else{
		printf("Task1任务创建失败\r\n");
		APP_FatalStop(APP_FAULT_TASK1_CREATE);
	}
	
	/* 动态创建Task2任务 */
	xReturn = xTaskCreate(
											 (TaskFunction_t         )Task2,									/* 任务函数 */
											 (const char *   				 )"Task2",								/* 任务名称 */
											 (configSTACK_DEPTH_TYPE )TASK2_STK_SIZE,					/* 任务堆栈大小 */
											 (void * 								 )NULL,										/* 传递给任务函数的参数 */
											 (UBaseType_t						 )TASK2_PRIO,							/* 任务优先级 */
											 (TaskHandle_t * 				 )&Task2_Handler);				/* 任务句柄 */
	
	if(xReturn == pdPASS){
		printf("Task2任务创建成功\r\n");
	}
	else{
		printf("Task2任务创建失败\r\n");
		APP_FatalStop(APP_FAULT_TASK2_CREATE);
	}
	
	taskEXIT_CRITICAL();						/* 退出临界区 */
	vTaskDelete(StartTask_Handler); /* 删除开始任务 */
}



/**********************************************************
* @funcName ：Task1
* @brief    ：项目控制任务
* @param    ：void* parameter(传入参数,未用到)
* @retval   ：void
* @details  ：
*							1.处理温湿度消息、按键和电机控制
*							2.检查采集超时
*							3.更新系统运行指示灯
* @fn       ：
************************************************************/
static void Task1(void* parameter)
{
	
	uint8_t key_value = 0;
	uint8_t timeout_reported = 0;
	
	sensor_message_t message;
	
	TickType_t last_wake_time;
	TickType_t last_led_time;
	TickType_t last_sensor_time;
	TickType_t current_time;
	
	int32_t temperature_abs;
	const char *temperature_sign;
	
	/* 初始化项目控制状态 */
	 APP_Control_Init();
	
	/* 初始化报警状态及LED3，仅在任务开始时执行一次 */
	APP_Alarm_Init();
	
	/* 控制状态初始化后，在绘制初始画面 */
	display_status = APP_Display_Init();
	
	if(display_status != HAL_OK){
		display_error_reported = 1;
		
		printf("[OLED] 初始化刷新失败，状态:%u\r\n",
					 (unsigned int)display_status);
	}
	
	/* 记录任务开始运行时的系统节拍 */
	last_wake_time = xTaskGetTickCount();
	last_led_time = last_wake_time;
	last_sensor_time = last_wake_time;
	last_display_time = last_wake_time;
	
	/* 从任务初始化完成后开始计算诊断输出间隔 */
	last_diag_time = last_wake_time;
	
	while(1){
		/****************   接收采集结果   ****************/
		if(xQueueReceive(SensorQueue_Handler, &message, 0) == pdPASS){
			last_sensor_time = xTaskGetTickCount();
			timeout_reported = 0;
			
			if(message.valid == 1){
				/* 把有效温度交给应用控制模块 */
				APP_Control_UpdateTemperature(message.data.temperature_x10, 1);
				
				/* 根据温度更新报警条件 */
				APP_Alarm_UpdateTemperature(message.data.temperature_x10, 1);
				
				/* 保存本次有效温湿度，供屏幕刷新使用 */
				APP_Display_UpdateSensor(&message.data, 1);
				
				/* 拆分温度符号、整数部分和小数部分 */
				temperature_abs = message.data.temperature_x10;
				temperature_sign = "";
				
				if(temperature_abs < 0){
					temperature_abs = -temperature_abs;
					temperature_sign = "-";
				}
				
				printf("[SENSOR] 温度：%s%ld.%ld C, 湿度：%u.%u %%\r\n",
							 temperature_sign,
							 (long)(temperature_abs / 10),
							 (long)(temperature_abs % 10),
							 (unsigned int)(message.data.humidity_x10 / 10),
							 (unsigned int)(message.data.humidity_x10 % 10));
			}
			else{
				/* valid为0时，温度参数不参与判断 */
				APP_Control_UpdateTemperature(0, 0);
				
				/* 数据无效，触发传感器异常报警 */
				APP_Alarm_UpdateTemperature(0, 0);
				
				/* 屏幕显示采集异常，不再显示旧温湿度*/
				APP_Display_UpdateSensor(NULL, 0);
				
				printf("[SENSOR] 采集失败，自动模式采用全速通风\r\n");
			}
		}
		
		/****************   检查采集超时   ****************/
		current_time = xTaskGetTickCount();
		
		if((TickType_t)(current_time - last_sensor_time) >= pdMS_TO_TICKS(3000)){
			if(timeout_reported == 0){
				timeout_reported = 1;
				APP_Control_UpdateTemperature(0, 0);
				
				/* 长时间没有收到采集结果，触发传感器异常报警 */
				APP_Alarm_UpdateTemperature(0, 0);
				
				/* 屏幕显示采集异常，不再显示旧温湿度 */
				APP_Display_UpdateSensor(NULL, 0);
				
				printf("[SENSOR] 超时3秒未收到结果，自动模式采用全速通风\r\n");
			}
		}	
		
		/****************   按键事件处理   ****************/
		key_value = KEY_Scan();
		
		if(key_value != 0){
			APP_Control_HandleKey(key_value);
		}
		
		/****************   系统运行指示   ****************/
		current_time = xTaskGetTickCount();
		
		/* 每经过约500ms，翻转一次LED1 */
		if((TickType_t)(current_time - last_led_time) >= pdMS_TO_TICKS(500)){
			last_led_time = current_time;
			
			LED1_TOGGLE;
		}
		
		/**************   电机启动过程处理   **************/
		APP_Control_Process();
		
		/****************   报警指示处理   ****************/
		APP_Alarm_Process();
		
		/****************   参数延迟保存   ****************/
		APP_Settings_Process();
		
		/****************   OLED定期刷新   ****************/
		current_time = xTaskGetTickCount();
		
		if((TickType_t)(current_time - last_display_time)>= pdMS_TO_TICKS(APP_DISPLAY_REFRESH_MS)){
			last_display_time = current_time;
			
			display_status = APP_Display_Refresh();
			
			if(display_status != HAL_OK){
				/* 同一段持续故障只打印一次 */
				if(display_error_reported == 0){
					display_error_reported = 1;
					
					printf("[OLED] 刷新失败，状态:%u\r\n",
								(unsigned int)display_status);
				}
			}
			else{
				/* 恢复成功后，允许下次故障再次报告 */
				display_error_reported = 0;
			}
		}
		
		/****************   运行资源诊断   ****************/
		current_time = xTaskGetTickCount();
		
		if((TickType_t)(current_time - last_diag_time) >=
			  pdMS_TO_TICKS(APP_DIAG_INTERVAL_MS))
		{
			last_diag_time = current_time;
		
		/*
		 * NULL表示查阅当前正在执行的任务。
		 * 这里位于Task1，所以查询的是Task1。
		 */
		task1_stack_free_words = uxTaskGetStackHighWaterMark(NULL);
		
		/* 查询FreeRTOS动态内存池，返回单位：字节 */
		heap_free_bytes = xPortGetFreeHeapSize();
		heap_min_free_bytes = xPortGetMinimumEverFreeHeapSize();
		
		/*
		 * 栈查询返回"字数"，乘以一个StackType_t的大小，
		 * 转换为字节后打印
		 */
		printf("[DIAG] T1堆栈最小空闲空间=%lu B\r\n",
					 (unsigned long)(task1_stack_free_words * sizeof(StackType_t)));
		
		/*
		 * 只有Task2创建成功后才能使用其句柄查询。
		 * NULL传给栈查询函数会查询当前任务，不能表示Task2。
		 */
		 if(Task2_Handler != NULL){
			task2_stack_free_words = uxTaskGetStackHighWaterMark(Task2_Handler);
			 
			 printf("[DIAG] T2堆栈最小空闲空间=%lu B\r\n",
					 (unsigned long)(task2_stack_free_words * sizeof(StackType_t)));
		 }
		 else{
			printf("[DIAG] T2并未创建\r\n");
		 }
		 
		 printf("[DIAG] 动态内存池当前剩余空间=%lu B, 动态内存池历史剩余最小空间=%lu B\r\n",
						(unsigned long)heap_free_bytes,
						(unsigned long)heap_min_free_bytes);
		}
		
		/****************   任务周期控制   ****************/
		/* 以5ms为目标周期执行任务 */
		vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(5));
	}
}



/**********************************************************
* @funcName ：Task2
* @brief    ：温湿度采集任务
* @param    ：void* parameter(传入参数,未用到)
* @retval   ：void
* @details  ：每秒启动一次采集，将结果发送到队列
* @fn       ：
************************************************************/
static void Task2(void* parameter)
{
	sensor_message_t message = {0};
	
	gxht3l_status_t read_status;
	HAL_StatusTypeDef hal_status;
	
	TickType_t last_wake_time;
	
	
	/* 给传感器预留上电稳定时间 */
	vTaskDelay(pdMS_TO_TICKS(50));
	
	/* 记录采集任务的周期起点 */
	last_wake_time = xTaskGetTickCount();
	
	
	while(1){
		/* 每次采集开始时，先将结果标记为无效 */
		message.valid = 0;
		
		/*****************   启动测量   *****************/
		hal_status = MY_GXHT3L_StartMeasure();
		if(hal_status == HAL_OK){
			/* 等待测量完成，期间其他就绪任务可以运行 */
			vTaskDelay(pdMS_TO_TICKS(20));
			
			/*****************   读取结果   *****************/
			read_status = MY_GXHT3L_ReadResult(&message.data);
			
			if(read_status == GXHT3L_OK){
				/* 只有通信和CRC都成功，才标记为有效 */
				message.valid = 1;
			}
		}
		
		/* 无论采集成功或失败，都将本次结果交给Task1 */
		xQueueOverwrite(SensorQueue_Handler, &message);
		
		/* 以1秒为目标周期开始下一次采集 */
		vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(1000));
	}
}


