#ifndef __TEST_DRV_LED_H__
#define __TEST_DRV_LED_H__

/**
 * @brief led 驱动测试
 *
 * 依次验证参数合法性检查以及点亮、熄灭、翻转接口。
 * LED 引脚由 test_drv_led.c 中的 TEST_DRV_LED_PIN 指定（默认 GPIO2），
 * 其中包含阻塞延时，建议在任务上下文中调用。
 */
void test_drv_led(void);

#endif /* __TEST_DRV_LED_H__ */
