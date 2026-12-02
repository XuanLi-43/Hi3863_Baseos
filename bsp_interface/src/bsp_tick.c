#include "bsp_tick.h"

/**
 * @brief 初始化 systick
 */
void bsp_tick_init(void)
{
    uapi_systick_init();
}

/**
 * @brief 去初始化 systick
 */
void bsp_tick_deinit(void)
{
    uapi_systick_deinit();
}

/**
 * @brief 清零 systick 计数
 *
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_tick_count_clear(void)
{
    errcode_t ret;

    ret = uapi_systick_count_clear();
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 获取 systick 当前计数
 *
 * @param [in] unit 计数单位
 * @return 指定单位下的系统运行计数
 */
uint64_t bsp_tick_get_time_count(bsp_tick_unit_t unit)
{
    uint64_t time_count;

    switch(unit)
    {
        case BSP_TICK_UNIT_US: 
        time_count = uapi_systick_get_us();
        break;

        case BSP_TICK_UNIT_MS:
        time_count = uapi_systick_get_ms();
        break;

        case BSP_TICK_UNIT_S: 
        time_count = uapi_systick_get_s();
        break;
    }

    return time_count;
}

/**
 * @brief 阻塞延时
 *
 * 基于 systick 忙等待实现，延时期间占用 CPU，不会让出调度；
 * 任务上下文中需要让出 CPU 的延时请使用操作系统提供的睡眠接口。
 *
 * @param [in] unit        延时单位
 * @param [in] delay_count 延时数值
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_tick_set_delay(bsp_tick_unit_t unit, uint64_t delay_count)
{
    errcode_t ret;

    switch(unit)
    {
        case BSP_TICK_UNIT_US:
        ret = uapi_systick_delay_us(delay_count);
        if(ret != ERRCODE_SUCC)
        {
            return ERRCODE_FAIL;
        }
        break;

        case BSP_TICK_UNIT_MS:
        ret = uapi_systick_delay_ms(delay_count);
        if(ret != ERRCODE_SUCC)
        {
            return ERRCODE_FAIL;
        }
        break;

        case BSP_TICK_UNIT_S:
        ret = uapi_systick_delay_s(delay_count);
        if(ret != ERRCODE_SUCC)
        {
            return ERRCODE_FAIL;
        }
        break;
    }

    return ERRCODE_SUCC;
}