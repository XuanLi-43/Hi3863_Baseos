#ifndef __BSP_TICK_H__
#define __BSP_TICK_H__

#include "pinctrl.h"
#include "systick.h"

typedef enum bsp_tick_unit
{
    us,                                                     /* 微秒 */

    ms,                                                     /* 毫秒 */

    s,                                                      /* 秒 */

}bsp_tick_unit_t;

/**
 * @brief 初始化 systick
 */
void bsp_tick_init(void);

/**
 * @brief 去初始化 systick
 */
void bsp_tick_deinit(void);

/**
 * @brief 清零 systick 计数
 *
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_tick_count_clear(void);

/**
 * @brief 获取 systick 当前计数
 *
 * @param [in] unit 计数单位（us/ms/s）
 * @return 指定单位下的系统运行计数
 */
uint64_t bsp_tick_get_time_count(bsp_tick_unit_t unit);

/**
 * @brief 阻塞延时
 *
 * 基于 systick 忙等待实现，延时期间占用 CPU，不会让出调度；
 * 任务上下文中需要让出 CPU 的延时请使用操作系统提供的睡眠接口。
 *
 * @param [in] unit        延时单位（us/ms/s）
 * @param [in] delay_count 延时数值
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_tick_set_delay(bsp_tick_unit_t unit, uint64_t delay_count);

#endif /* __BSP_TICK_H__ */

