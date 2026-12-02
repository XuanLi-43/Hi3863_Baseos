/* 日志模块前缀，必须定义在包含 common_log.h 之前，且只在本源文件中定义 */
#define log_fmt(fmt)                "[test_drv_led] " fmt

#include <stddef.h>
#include "test_drv_led.h"
#include "drv_led.h"
#include "common_log.h"
#include "schedule/osal_task.h"

/* 测试使用的 LED 引脚，按开发板实际接线修改 */
#ifndef TEST_DRV_LED_PIN
#define TEST_DRV_LED_PIN            2
#endif

/* LED 点亮电平，低电平点亮时填 GPIO_LEVEL_LOW */
#ifndef TEST_DRV_LED_ACTIVE_LEVEL
#define TEST_DRV_LED_ACTIVE_LEVEL   GPIO_LEVEL_HIGH
#endif

#define TEST_DRV_LED_DELAY_MS       300     /* 亮灭间隔时间 */
#define TEST_DRV_LED_BLINK_TIMES    3       /* 闪烁次数 */

/* 测试结果打印，cond 为真打印 PASS，否则打印 FAIL */
#define TEST_DRV_LED_CHECK(cond, desc)                                  \
    do {                                                                \
        if(cond) {                                                      \
            log_info("PASS: %s\r\n", (desc));                           \
        } else {                                                        \
            log_err("FAIL: %s\r\n", (desc));                            \
        }                                                               \
    } while(0)

/**
 * @brief 参数合法性检查测试
 *
 * 所有对外接口传入 NULL 时应返回 ERRCODE_INVALID_PARAM。
 */
static void test_drv_led_check_param(void)
{
    TEST_DRV_LED_CHECK(drv_led_init(NULL) == ERRCODE_INVALID_PARAM, "init NULL 参数检查");
    TEST_DRV_LED_CHECK(drv_led_on(NULL) == ERRCODE_INVALID_PARAM, "on NULL 参数检查");
    TEST_DRV_LED_CHECK(drv_led_off(NULL) == ERRCODE_INVALID_PARAM, "off NULL 参数检查");
    TEST_DRV_LED_CHECK(drv_led_set_toggle(NULL) == ERRCODE_INVALID_PARAM, "toggle NULL 参数检查");
}

/**
 * @brief 点亮、熄灭、翻转功能测试
 *
 * @param [in] led_cfg led 配置结构体指针
 */
static void test_drv_led_blink(drv_led_cfg_t *led_cfg)
{
    int i;

    /* 初始化后应默认点亮 */
    TEST_DRV_LED_CHECK(drv_led_init(led_cfg) == ERRCODE_SUCC, "init 初始化");

    for(i = 0; i < TEST_DRV_LED_BLINK_TIMES; i++)
    {
        TEST_DRV_LED_CHECK(drv_led_off(led_cfg) == ERRCODE_SUCC, "off 熄灭");
        osal_msleep(TEST_DRV_LED_DELAY_MS);

        TEST_DRV_LED_CHECK(drv_led_on(led_cfg) == ERRCODE_SUCC, "on 点亮");
        osal_msleep(TEST_DRV_LED_DELAY_MS);
    }

    TEST_DRV_LED_CHECK(drv_led_set_toggle(led_cfg) == ERRCODE_SUCC, "toggle 翻转");
    osal_msleep(TEST_DRV_LED_DELAY_MS);
}

/**
 * @brief led 驱动测试入口
 */
void test_drv_led(void)
{
    drv_led_cfg_t led_cfg = {
        .led_gpio_cfg = {
            .pin  = TEST_DRV_LED_PIN,
            .mode = HAL_PIO_FUNC_GPIO,
            .dir  = GPIO_DIRECTION_OUTPUT,
            .pull = PIN_PULL_TYPE_DISABLE,
        },
        .active_level = TEST_DRV_LED_ACTIVE_LEVEL,
    };

    log_info("test start\r\n");

    test_drv_led_check_param();
    test_drv_led_blink(&led_cfg);

    log_info("test done\r\n");
}
