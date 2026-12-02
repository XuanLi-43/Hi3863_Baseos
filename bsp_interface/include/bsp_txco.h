#ifndef __BSP_TXCO_H__
#define __BSP_TXCO_H__

#include "pinctrl.h"
#include "tcxo.h"

typedef enum bsp_txco_unit
{
    BSP_TXCO_UNIT_US,                                        /* 微秒 */

    BSP_TXCO_UNIT_MS,                                        /* 毫秒 */

}bsp_txco_unit_t;

/**
 * @brief 初始化 TCXO
 *
 * @return ERRCODE_SUCC 成功，其他值为驱动返回的错误码
 */
errcode_t bsp_txco_init(void);

/**
 * @brief 去初始化 TCXO
 *
 * @return ERRCODE_SUCC 成功，其他值为驱动返回的错误码
 */
errcode_t bsp_txco_deinit(void);

/**
 * @brief 获取 TCXO 当前计数
 *
 * @param [in] unit 计数单位
 * @return 指定单位下的 TCXO 计数，无效单位返回 0
 */
uint64_t bsp_txco_get_time_count(bsp_txco_unit_t unit);

/**
 * @brief 阻塞延时
 *
 * 基于 TCXO 忙等待实现，延时期间占用 CPU，不会让出调度。
 * 任务上下文中需要让出 CPU 的延时请使用操作系统提供的睡眠接口。
 *
 * @param [in] unit        延时单位
 * @param [in] delay_count 延时数值，最大为 UINT32_MAX
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_txco_set_delay(bsp_txco_unit_t unit, uint64_t delay_count);

#endif /* __BSP_TXCO_H__ */


