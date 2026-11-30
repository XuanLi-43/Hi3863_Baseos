#include "drv_led.h"

/**
 * @brief 初始化 led驱动
 *
 * 根据配置结构体完成 LED 所用 GPIO 的复用模式，输出方向配置，
 * 并将 LED 输出到配置的点亮电平（active_level），即初始化后默认点亮。
 *
 * @param [in] led_cfg led 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_init(const drv_led_cfg_t *led_cfg)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if(led_cfg == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 配置 led 所用 GPIO */
    ret = bsp_gpio_set_config(&led_cfg->led_gpio_cfg);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    /* 输出点亮电平，保证初始化后 led 状态确定 */
    ret = drv_led_on(led_cfg);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 设置 led输出电平（内部接口）
 *
 * 统一的高/低电平输出实现，点亮/熄灭与电平的对应关系由硬件极性决定。
 *
 * @param [in] led_cfg led 配置结构体指针
 * @param [in] level   目标电平（GPIO_LEVEL_LOW/GPIO_LEVEL_HIGH）
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
static errcode_t drv_led_set_level(const drv_led_cfg_t *led_cfg, gpio_level_t level)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if(led_cfg == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 输出目标电平 */
    ret = bsp_gpio_set_val(&led_cfg->led_gpio_cfg, level);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 点亮 led
 *
 * 按配置的 active_level 输出点亮电平，调用方无需关心硬件极性。
 *
 * @param [in] led_cfg led 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_set_on(const drv_led_cfg_t *led_cfg)
{
    /* 参数合法性检查 */
    if(led_cfg == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 输出点亮电平 */
    return drv_led_set_level(led_cfg, led_cfg->active_level);
}

/**
 * @brief 熄灭 led
 *
 * 输出与 active_level 相反的电平，调用方无需关心硬件极性。
 *
 * @param [in] led_cfg led 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_set_off(const drv_led_cfg_t *led_cfg)
{
    gpio_level_t off_level;

    /* 参数合法性检查 */
    if(led_cfg == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 熄灭火平为点亮电平的反相 */
    off_level = (led_cfg->active_level == GPIO_LEVEL_HIGH) ? GPIO_LEVEL_LOW : GPIO_LEVEL_HIGH;

    /* 输出熄灭火平 */
    return drv_led_set_level(led_cfg, off_level);
}

/**
 * @brief 翻转 led输出电平
 *
 * 读取当前输出电平并取反，用于 blink 等周期性闪烁场景。
 *
 * @param [in] led_cfg led 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_set_toggle(const drv_led_cfg_t *led_cfg)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if(led_cfg == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 翻转输出电平 */
    ret = bsp_gpio_toggle(&led_cfg->led_gpio_cfg);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}
