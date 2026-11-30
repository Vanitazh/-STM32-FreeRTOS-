#include "delay.h"

/*
 * STM32F103RCT6 使用 Cortex-M3 内核。
 *
 * 使用 DWT->CYCCNT 记录 CPU 周期数实现延时。
 * 不修改 FreeRTOS 使用的 SysTick 配置。
 */

static uint32_t g_cycles_per_us = 0;

/**
 * @brief 初始化 DWT 周期计数器
 * @note  在系统时钟配置完成后调用一次
 */
void delay_init(void)
{
    /* 开启 DWT 所需的跟踪功能 */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    /* 清零周期计数器 */
    DWT->CYCCNT = 0;

    /* 开启周期计数器 */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* 根据当前 CPU 时钟计算每微秒的周期数 */
    g_cycles_per_us = HAL_RCC_GetHCLKFreq() / 1000000U;
}

/**
 * @brief 微秒延时
 * @param us 延时时间，单位：微秒
 */
void delay_us(uint32_t us)
{
    uint32_t start;
    uint32_t cycles;
    uint32_t chunk;

    if (g_cycles_per_us == 0U)
    {
        delay_init();
    }

    while (us > 0U)
    {
        /*
         * 分段处理，避免 us * g_cycles_per_us 溢出。
         * 每段最多延时 1000us。
         */
        chunk = (us > 1000U) ? 1000U : us;
        cycles = chunk * g_cycles_per_us;
        start = DWT->CYCCNT;

        /* 无符号减法可正确处理32位计数器回绕 */
        while ((uint32_t)(DWT->CYCCNT - start) < cycles)
        {
            __NOP();
        }

        us -= chunk;
    }
}

/**
 * @brief 毫秒延时
 * @param ms 延时时间，单位：毫秒
 */
void delay_ms(uint16_t ms)
{
    while (ms > 0U)
    {
        delay_us(1000U);
        ms--;
    }
}


