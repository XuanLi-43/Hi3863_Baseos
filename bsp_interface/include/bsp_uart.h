#ifndef __BSP_UART_H__
#define __BSP_UART_H__

#include "bsp_config_defaults.h"
#include "pinctrl.h"
#include "uart.h"

typedef struct bsp_uart_cfg                               /* UART 基础配置，只包含引脚和串口参数 */
{
    uart_bus_t           bus;                             /* 选择串口号 */

    uint32_t             baudrate;                        /* 设置波特率 */

    uart_data_bit_t      data_bits;                       /* 设置数据位 */

    uart_stop_bit_t      stop_bits;                       /* 设置停止位*/

    uart_parity_t        parity;                          /* 设置校验位 */

    uart_flow_ctrl_t     flow_ctrl;                       /* 设置流控类型 */

    pin_t                tx_pin;                          /* 选择 TX 引脚编号 */

    pin_t                rx_pin;                          /* 选择 RX 引脚编号 */

    pin_mode_t           tx_pin_mode;                     /* 设置 TX 引脚复用模式，按开发板引脚复用表填写 */

    pin_mode_t           rx_pin_mode;                     /* 设置 RX 引脚复用模式，按开发板引脚复用表填写 */

    uint8_t              *rx_buffer;                      /* 接收缓冲区指针，由用户提供 */

    size_t               rx_buffer_size;                  /* 接收缓冲区长度 */

} bsp_uart_cfg_t;

/**
 * @brief 初始化 UART
 *
 * 依次配置 TX/RX 引脚复用模式、串口参数和接收缓冲区，初始化完成后重新下发一次串口属性，
 * 保证流控等参数生效。已初始化过的串口会先关闭再重新初始化。
 *
 * 使用示例：
 * @code
 * static uint8_t g_uart_rx_buff[128];
 * bsp_uart_cfg_t cfg = {
 *     .bus = UART_BUS_1,
 *     .baudrate = 115200,
 *     .data_bits = UART_DATA_BIT_8,
 *     .stop_bits = UART_STOP_BIT_1,
 *     .parity = UART_PARITY_NONE,
 *     .flow_ctrl = UART_FLOW_CTRL_NONE,
 *     .tx_pin = BSP_UART_TX_PIN,
 *     .rx_pin = BSP_UART_RX_PIN,
 *     .tx_pin_mode = PIN_MODE_1,
 *     .rx_pin_mode = PIN_MODE_1,
 *     .rx_buffer = g_uart_rx_buff,
 *     .rx_buffer_size = sizeof(g_uart_rx_buff),
 * };
 * bsp_uart_init(&cfg);
 * @endcode
 *
 * @param [in] uart_cfg UART 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空、总线号非法或未指定接收缓冲区，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_init(const bsp_uart_cfg_t *uart_cfg);

/**
 * @brief 去初始化 UART
 *
 * 注销接收回调并关闭串口，释放串口占用的引脚。
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或总线号非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_deinit(const bsp_uart_cfg_t *uart_cfg);

/**
 * @brief 查询 UART 是否有待发送的数据
 *
 * 可用于判断发送缓冲区中的数据是否已全部发出。
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return true 仍有待发送数据，false 发送完成
 */
bool bsp_uart_has_pending_transmissions(const bsp_uart_cfg_t *uart_cfg);

/**
 * @brief 查询 UART 接收 FIFO 是否为空
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return true 接收 FIFO 为空，false 有数据待读取
 */
bool bsp_uart_rx_fifo_is_empty(const bsp_uart_cfg_t *uart_cfg);

/**
 * @brief 查询 UART 发送 FIFO 是否为空
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return true 发送 FIFO 为空，false 仍有数据待发送
 */
bool bsp_uart_tx_fifo_is_empty(const bsp_uart_cfg_t *uart_cfg);

#if BSP_UART_USE_RX
/**
 * @brief 轮询读取 UART 数据
 *
 * 阻塞读取，直到收满 size 字节才返回。读取期间持有中断锁，会占用 CPU、
 * 影响其他中断响应，不适合大数据量或高实时性场景；持续接收建议使用
 * 接收回调接口。
 *
 * @param [in]  uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @param [out] buf      接收数据缓冲区指针
 * @param [in]  size     期望读取的字节数
 * @param [out] received 实际读取字节数，传 NULL 表示不关心
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败（未读满 size 字节，见 received）
 */
errcode_t bsp_uart_read(const bsp_uart_cfg_t *uart_cfg, uint8_t *buf, uint32_t size, uint32_t *received);

typedef struct bsp_uart_rx_cb_cfg                        /* UART 接收回调配置 */
{
    uart_rx_condition_t condition;                        /* 回调触发条件 */

    uint32_t            size;                             /* 触发条件涉及数据长度时的长度，否则填 0 */

    uart_rx_callback_t  callback;                         /* 接收回调函数，在中断上下文执行 */

} bsp_uart_rx_cb_cfg_t;

/**
 * @brief 注册 UART 接收回调
 *
 * 回调由接收触发条件驱动，运行在中断上下文：不能阻塞、不能做耗时操作。
 * 回调参数中的 buffer 在回调返回后即释放，需要保留数据时必须当场拷贝。
 *
 * 使用示例：
 * @code
 * static void uart_rx_handler(const void *buffer, uint16_t length, bool error)
 * {
 *     // 中断上下文，只做拷贝、置标志等轻量操作
 *     unused(buffer);
 *     unused(length);
 *     unused(error);
 * }
 *
 * bsp_uart_rx_cb_cfg_t rx_cb_cfg = {
 *     .condition = UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,
 *     .size = 16,
 *     .callback = uart_rx_handler,
 * };
 * bsp_uart_register_rx_callback(&cfg, &rx_cb_cfg);
 * @endcode
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @param [in] rx_cfg   接收回调配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空、总线号非法或回调为空，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_register_rx_callback(const bsp_uart_cfg_t *uart_cfg, const bsp_uart_rx_cb_cfg_t *rx_cfg);

/**
 * @brief 注销 UART 接收回调
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或总线号非法
 */
errcode_t bsp_uart_unregister_rx_callback(const bsp_uart_cfg_t *uart_cfg);

#endif /* BSP_UART_USE_RX */

#if BSP_UART_USE_TX
typedef struct bsp_uart_tx_cfg                            /* UART 发送配置 */
{
    uart_tx_callback_t  callback;                         /* 发送完成回调，为 NULL 时轮询发送，否则中断异步发送 */

    void               *params;                           /* 透传给发送完成回调的参数 */

} bsp_uart_tx_cfg_t;

/**
 * @brief 发送 UART 数据
 *
 * tx_cfg 为 NULL 或 callback 为 NULL 时，采用轮询方式阻塞发送；
 * 指定 callback 时采用中断方式异步发送，发送完成后在中断上下文回调。
 *
 * @note 中断发送时 buffer 需要一直有效到回调触发为止，且回调中不能执行阻塞操作。
 *
 * 使用示例：
 * @code
 * uint8_t msg[] = "hello\r\n";
 *
 * // 轮询阻塞发送
 * bsp_uart_write(&cfg, msg, sizeof(msg) - 1, NULL, NULL);
 *
 * // 中断异步发送
 * static void uart_tx_done(const void *buffer, uint32_t length, const void *params)
 * {
 *     // 中断上下文，只做置标志等轻量操作
 * }
 * bsp_uart_tx_cfg_t tx_cfg = {
 *     .callback = uart_tx_done,
 *     .params = NULL,
 * };
 * bsp_uart_write(&cfg, msg, sizeof(msg) - 1, NULL, &tx_cfg);
 * @endcode
 *
 * @param [in]  uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @param [in]  buf      待发送数据指针
 * @param [in]  size     发送长度
 * @param [out] written  实际发送字节数，传 NULL 表示不关心
 * @param [in]  tx_cfg   发送配置，NULL 表示轮询发送
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败或未发送完整（见 written）
 */
errcode_t bsp_uart_write(const bsp_uart_cfg_t *uart_cfg, const uint8_t *buf, uint32_t size,
                         uint32_t *written, const bsp_uart_tx_cfg_t *tx_cfg);
#endif /* BSP_UART_USE_TX */

#if BSP_UART_USE_TX_DMA
typedef struct bsp_uart_dma_cfg                           /* UART DMA 传输配置 */
{
    uint8_t             src_width;                        /* 源端数据宽度：0=1字节，1=2字节，2=4字节 */

    uint8_t             dest_width;                       /* 目的端数据宽度：0=1字节，1=2字节，2=4字节 */

    uint8_t             burst_length;                     /* 每次 burst 传输的数据个数：0=1，1=4，2=8，3=16 */

    uint8_t             priority;                         /* DMA 通道优先级：0~3 */

} bsp_uart_dma_cfg_t;

/**
 * @brief 通过 DMA 发送 UART 数据
 *
 * SDK 内部会等待 DMA 传输完成后才返回（约 1 秒超时），返回即表示数据已搬入 UART；
 * 是否真正发到线上，需由上层轮询 bsp_uart_has_pending_transmissions() 和
 * bsp_uart_tx_fifo_is_empty() 确认。
 *
 * @note 传输期间 buffer 必须保持有效，不能是即将释放的栈变量。
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @param [in] buf      待发送数据指针
 * @param [in] size     发送长度
 * @param [in] dma_cfg  DMA 传输配置
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_write_dma(const bsp_uart_cfg_t *uart_cfg, const void *buf, uint32_t size,
                             const bsp_uart_dma_cfg_t *dma_cfg);

/**
 * @brief 通过 DMA 接收 UART 数据
 *
 * SDK 内部会等待 DMA 传输完成，且没有超时机制：对端不发数据时本函数会一直阻塞，
 * 使用前请确认数据一定会到来；持续接收建议使用接收回调接口。
 *
 * @note 接收期间 buffer 必须保持有效，且长度需覆盖本次接收的数据量。
 *
 * @param [in]  uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @param [out] buf      接收数据缓冲区指针
 * @param [in]  size     接收长度
 * @param [in]  dma_cfg  DMA 传输配置
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_read_dma(const bsp_uart_cfg_t *uart_cfg, void *buf, uint32_t size,
                            const bsp_uart_dma_cfg_t *dma_cfg);
#endif /* BSP_UART_USE_TX_DMA */

#endif /* __BSP_UART_H__ */
