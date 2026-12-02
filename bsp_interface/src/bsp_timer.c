#include "bsp_timer.h"

/**
 * @brief 初始化定时器模块
 *
 * 对应 uapi_timer_init，全系统只能调用一次，且必须在 bsp_timer_adapter 之前调用。
 *
 * @note 不允许在中断上下文中调用。
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_init(void)
{
    errcode_t ret;

    ret = uapi_timer_init();
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 去初始化定时器模块
 *
 * 对应 uapi_timer_deinit。调用前必须已对全部逻辑定时器执行 bsp_timer_delete。
 *
 * @note 不允许在中断上下文中调用。
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_deinit(void)
{
    errcode_t ret;

    ret = uapi_timer_deinit();
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 适配一路硬件定时器
 *
 * 配置硬件定时器索引对应的中断号和优先级，对应 uapi_timer_adapter。
 * 同一个 index 只能适配一次，重复适配会重复申请中断。
 *
 * @note 必须在 bsp_timer_init 之后、bsp_timer_create 之前调用；
 *       不允许在中断上下文中调用。
 *
 * @param [in] cfg 硬件定时器配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或索引非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_adapter(const bsp_timer_cfg_t *cfg)
{
    errcode_t ret;

    /* 参数合法性检查，索引必须是有效硬件定时器 */
    if((cfg == NULL) || ((uint32_t)cfg->index >= (uint32_t)TIMER_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    ret = uapi_timer_adapter(cfg->index, cfg->int_id, cfg->int_priority);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 创建一个逻辑定时器
 *
 * 对应 uapi_timer_create。同一个硬件索引可以创建多个逻辑定时器。
 *
 * @note 调用前必须已对创建时使用的 index 执行过 bsp_timer_adapter；
 *       同一个 timer 在 delete 之前不能重复 create，也不能拷贝后重复使用；
 *       不允许在中断上下文中调用。
 *
 * @param [out] timer 逻辑定时器实例
 * @param [in]  index 硬件定时器索引：TIMER_INDEX_0 ~ TIMER_INDEX_2
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或索引非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_create(bsp_timer_handle_t *timer, timer_index_t index)
{
    errcode_t ret;

    /* 参数合法性检查，索引必须是有效硬件定时器 */
    if((timer == NULL) || ((uint32_t)index >= (uint32_t)TIMER_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* create 失败时保持 NULL，便于调用方判定定时器是否可用 */
    timer->handle = NULL;

    ret = uapi_timer_create(index, &timer->handle);
    if(ret != ERRCODE_SUCC)
    {
        timer->handle = NULL;
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 删除一个逻辑定时器
 *
 * 先停止定时器再删除，保证删除后不再触发回调，成功后 handle 置空。
 *
 * @note 必须在中断上下文之外调用；删除后该 timer 可重新 create。
 *
 * @param [in,out] timer 逻辑定时器实例
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或定时器未创建，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_delete(bsp_timer_handle_t *timer)
{
    errcode_t ret;

    /* 参数合法性检查，handle 为空表示尚未创建或已删除 */
    if((timer == NULL) || (timer->handle == NULL))
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 先停止，保证删除后不会再触发回调；定时器本就未启动时 stop 失败可忽略 */
    (void)uapi_timer_stop(timer->handle);

    ret = uapi_timer_delete(timer->handle);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    timer->handle = NULL;

    return ERRCODE_SUCC;
}

/**
 * @brief 启动逻辑定时器（单次触发）
 *
 * 超时到达后在中断上下文调用 callback，data 原样传入；触发后定时器不再自动重装，
 * 需要周期性触发时由调用方在回调或任务中再次调用本接口。
 * 对已启动的定时器再次调用相当于重新装载超时。
 *
 * @note 回调运行在中断上下文，不得阻塞、不得做耗时操作。
 *       callback 可能在 start 返回前就被触发，data 指向的资源必须在调用前有效，
 *       并保持到回调执行完毕或 bsp_timer_stop 返回为止。
 *       超时单位固定为微秒，毫秒到微秒的换算及溢出检查由调用方完成。
 *
 * @param [in] timer      逻辑定时器实例
 * @param [in] timeout_us 超时时间（微秒），取值范围 1 ~ bsp_timer_get_max_us()
 * @param [in] callback   超时回调，不得为 NULL，中断上下文执行
 * @param [in] data       透传给回调的参数，可为 0；若为指针需保证生命周期
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_start(bsp_timer_handle_t *timer, uint32_t timeout_us,
                          timer_callback_t callback, uintptr_t data)
{
    errcode_t ret;

    /* 参数合法性检查，timeout 为 0 或超过 SDK 上限均非法，data 允许为 0 */
    if((timer == NULL) || (timer->handle == NULL) || (callback == NULL) ||
       (timeout_us == 0) || (timeout_us > bsp_timer_get_max_us()))
    {
        return ERRCODE_INVALID_PARAM;
    }

    ret = uapi_timer_start(timer->handle, timeout_us, callback, data);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 停止逻辑定时器
 *
 * 对应 uapi_timer_stop。stop 返回后 SDK 保证不再调用启动时传入的 callback。
 *
 * @note 必须在中断上下文之外调用。
 *
 * @param [in] timer 逻辑定时器实例
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或定时器未创建，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_stop(bsp_timer_handle_t *timer)
{
    errcode_t ret;

    /* 参数合法性检查，handle 为空表示尚未创建或已删除 */
    if((timer == NULL) || (timer->handle == NULL))
    {
        return ERRCODE_INVALID_PARAM;
    }

    ret = uapi_timer_stop(timer->handle);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 获取定时器支持的最大超时时间
 *
 * 对应 uapi_timer_get_max_us，用于启动前校验 timeout_us。
 *
 * @note 必须在 bsp_timer_init 之后调用。
 * @return 最大超时时间（微秒）
 */
uint32_t bsp_timer_get_max_us(void)
{
    return uapi_timer_get_max_us();
}

/**
 * @brief 获取指定硬件定时器的当前计数值
 *
 * 对应 uapi_timer_get_current_time_us。
 *
 * @note index 必须已完成 bsp_timer_adapter；不允许在中断上下文中调用。
 *
 * @param [in]  index           硬件定时器索引：TIMER_INDEX_0 ~ TIMER_INDEX_2
 * @param [out] current_time_us 当前计数值（微秒）
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或索引非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_timer_get_current_time_us(timer_index_t index, uint32_t *current_time_us)
{
    errcode_t ret;

    /* 参数合法性检查，索引必须是有效硬件定时器 */
    if((current_time_us == NULL) || ((uint32_t)index >= (uint32_t)TIMER_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    ret = uapi_timer_get_current_time_us(index, current_time_us);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}
