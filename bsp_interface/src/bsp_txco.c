#include "bsp_txco.h"

/**
 * @brief 初始化 TCXO
 *
 * @return ERRCODE_SUCC 成功，其他值为驱动返回的错误码
 */
errcode_t bsp_txco_init(void)
{
    return uapi_tcxo_init();
}

/**
 * @brief 去初始化 TCXO
 *
 * @return ERRCODE_SUCC 成功，其他值为驱动返回的错误码
 */
errcode_t bsp_txco_deinit(void)
{
    return uapi_tcxo_deinit();
}

/**
 * @brief 获取 TCXO 当前计数
 *
 * @param [in] unit 计数单位
 * @return 指定单位下的 TCXO 计数，无效单位返回 0
 */
uint64_t bsp_txco_get_time_count(bsp_txco_unit_t unit)
{
    switch(unit)
    {
        case BSP_TXCO_UNIT_US:
        return uapi_tcxo_get_us();

        case BSP_TXCO_UNIT_MS:
        return uapi_tcxo_get_ms();

        default:
        return 0;
    }
}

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
errcode_t bsp_txco_set_delay(bsp_txco_unit_t unit, uint64_t delay_count)
{
    errcode_t ret;

    if(delay_count > UINT32_MAX)
    {
        return ERRCODE_FAIL;
    }

    switch(unit)
    {
        case BSP_TXCO_UNIT_US:
        ret = uapi_tcxo_delay_us((uint32_t)delay_count);
        break;

        case BSP_TXCO_UNIT_MS:
        ret = uapi_tcxo_delay_ms((uint32_t)delay_count);
        break;

        default:
        return ERRCODE_FAIL;
    }

    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}
