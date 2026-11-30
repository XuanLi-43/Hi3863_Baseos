#ifndef __DRV_LED_H__
#define __DRV_LED_H__

#include "bsp_gpio.h"

typedef struct drv_led_cfg
{
    bsp_gpio_cfg_t      led_gpio_cfg;                       /* 配置led基本信息 */

    gpio_level_t        active_level;                       /* led点亮电平（GPIO_LEVEL_LOW/GPIO_LEVEL_HIGH），由硬件极性决定，也是初始化后的默认输出电平 */

} drv_led_cfg_t;

/**
 * @brief 初始化 led驱动
 *
 * 根据配置结构体完成 LED 所用 GPIO 的复用模式，输出方向配置，
 * 并将 LED 输出到配置的点亮电平（active_level），即初始化后默认点亮。
 *
 * @param [in] led_cfg led 配置结构体指针，不允许为 NULL
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_init(const drv_led_cfg_t *led_cfg);

/**
 * @brief 点亮 led
 *
 * 按配置的 active_level 输出点亮电平，调用方无需关心硬件极性。
 *
 * @param [in] led_cfg led 配置结构体指针，不允许为 NULL
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_set_on(const drv_led_cfg_t *led_cfg);

/**
 * @brief 熄灭 led
 *
 * 输出与 active_level 相反的电平，调用方无需关心硬件极性。
 *
 * @param [in] led_cfg led 配置结构体指针，不允许为 NULL
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_set_off(const drv_led_cfg_t *led_cfg);

/**
 * @brief 翻转 led输出电平
 *
 * 读取当前输出电平并取反，用于 blink 等周期性闪烁场景。
 *
 * @param [in] led_cfg led 配置结构体指针，不允许为 NULL
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t drv_led_set_toggle(const drv_led_cfg_t *led_cfg);

#endif /* __DRV_LED_H__ */


