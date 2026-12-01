#include "bsp_uart.h"

#define BSP_UART_DEFAULT_BAUDRATE       115200U             /* 默认波特率 115200 */

/**
 * @brief 初始化 UART
 *
 * 依次配置 TX/RX 引脚复用模式、串口参数和接收缓冲区，
 * 初始化完成后重新下发一次串口属性，保证流控等参数生效。
 *
 * @param [in] uart_cfg UART 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空、总线号非法或未指定接收缓冲区，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_init(const bsp_uart_cfg_t *uart_cfg)
{
    errcode_t ret;
    uint32_t baudrate;

    uart_attr_t attr;
    uart_pin_config_t pin_config;
    uart_buffer_config_t buffer_config;

    /* 参数合法性检查，接收缓冲区必须由用户提供 */
    if((uart_cfg == NULL) || (uart_cfg->bus >= UART_BUS_MAX_NUM) ||
       (uart_cfg->rx_buffer == NULL) || (uart_cfg->rx_buffer_size == 0))
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 未配置时使用默认值 */
    baudrate = (uart_cfg->baudrate == 0) ? BSP_UART_DEFAULT_BAUDRATE : uart_cfg->baudrate;

    /* 已初始化的串口不会被重新配置，先关闭再重新初始化，保证新配置生效 */
    (void)uapi_uart_deinit(uart_cfg->bus);

    /* 配置 TX 引脚复用模式 */
    ret = uapi_pin_set_mode(uart_cfg->tx_pin, uart_cfg->tx_pin_mode);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    /* 配置 RX 引脚复用模式 */
    ret = uapi_pin_set_mode(uart_cfg->rx_pin, uart_cfg->rx_pin_mode);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    /* 串口基本参数 */
    attr.baud_rate = baudrate;
    attr.data_bits = uart_cfg->data_bits;
    attr.parity    = uart_cfg->parity;
    attr.flow_ctrl = uart_cfg->flow_ctrl;
    attr.stop_bits = uart_cfg->stop_bits;

    /* 串口引脚，未使用硬件流控时 RTS/CTS 引脚留空 */
    pin_config.tx_pin  = uart_cfg->tx_pin;
    pin_config.rx_pin  = uart_cfg->rx_pin;
    pin_config.cts_pin = PIN_NONE;
    pin_config.rts_pin = PIN_NONE;

    /* 接收缓冲区 */
    buffer_config.rx_buffer      = uart_cfg->rx_buffer;
    buffer_config.rx_buffer_size = uart_cfg->rx_buffer_size;

    /* 初始化串口 */
    ret = uapi_uart_init(uart_cfg->bus, &pin_config, &attr, NULL, &buffer_config);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    /* 初始化时未开启流控配置项，这里重新下发属性，使 flow_ctrl 等参数生效 */
    ret = uapi_uart_set_attr(uart_cfg->bus, &attr);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 去初始化 UART
 *
 * 注销接收回调并关闭串口，释放串口占用的引脚。
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或总线号非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_deinit(const bsp_uart_cfg_t *uart_cfg)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if((uart_cfg == NULL) || (uart_cfg->bus >= UART_BUS_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

#if BSP_UART_USE_RX
    /* 注销接收回调，避免回调访问已释放的接收缓冲区 */
    uapi_uart_unregister_rx_callback(uart_cfg->bus);
#endif  /* BSP_UART_USE_RX */

    ret = uapi_uart_deinit(uart_cfg->bus);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 查询 UART 是否有待发送的数据
 *
 * 可用于判断发送缓冲区中的数据是否已全部发出。
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return true 仍有待发送数据，false 发送完成
 */
bool bsp_uart_has_pending_transmissions(const bsp_uart_cfg_t *uart_cfg)
{
    return uapi_uart_has_pending_transmissions(uart_cfg->bus);
}

/**
 * @brief 查询 UART 接收 FIFO 是否为空
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return true 接收 FIFO 为空，false 有数据待读取
 */
bool bsp_uart_rx_fifo_is_empty(const bsp_uart_cfg_t *uart_cfg)
{
    return uapi_uart_rx_fifo_is_empty(uart_cfg->bus);
}

/**
 * @brief 查询 UART 发送 FIFO 是否为空
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return true 发送 FIFO 为空，false 仍有数据待发送
 */
bool bsp_uart_tx_fifo_is_empty(const bsp_uart_cfg_t *uart_cfg)
{
    return uapi_uart_tx_fifo_is_empty(uart_cfg->bus);
}

#if BSP_UART_USE_TX
/**
 * @brief 发送 UART 数据
 *
 * tx_cfg 为 NULL 或 callback 为 NULL 时，采用轮询方式阻塞发送；
 * 指定 callback 时采用中断方式异步发送，发送完成后在中断上下文回调。
 *
 * @note 中断发送时 buffer 需要一直有效到回调触发为止，且回调中不能执行阻塞操作。
 *
 * @param [in]  uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @param [in]  buf      待发送数据指针
 * @param [in]  size     发送长度
 * @param [out] written  实际发送字节数，传 NULL 表示不关心
 * @param [in]  tx_cfg   发送配置，NULL 表示轮询发送
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败或未发送完整（见 written）
 */
errcode_t bsp_uart_write(const bsp_uart_cfg_t *uart_cfg, const uint8_t *buf, uint32_t size,
                         uint32_t *written, const bsp_uart_tx_cfg_t *tx_cfg)
{
    errcode_t ret;
    int32_t write_count;

    /* 参数合法性检查 */
    if((uart_cfg == NULL) || (buf == NULL) || (size == 0) || (uart_cfg->bus >= UART_BUS_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    if(written != NULL)
    {
        *written = 0;
    }

    /* 未指定回调：轮询阻塞发送 */
    if((tx_cfg == NULL) || (tx_cfg->callback == NULL))
    {
        write_count = uapi_uart_write(uart_cfg->bus, buf, size, 0);
        if(write_count < 0)
        {
            return ERRCODE_FAIL;
        }

        if(written != NULL)
        {
            *written = (uint32_t)write_count;
        }

        return ((uint32_t)write_count == size) ? ERRCODE_SUCC : ERRCODE_FAIL;
    }

#if BSP_UART_USE_TX_INT
    /* 指定回调：中断异步发送，发送完成后回调通知 */
    ret = uapi_uart_write_int(uart_cfg->bus, buf, size, tx_cfg->params, tx_cfg->callback);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    /* 中断方式下整包已交给驱动，视为全部写入 */
    if(written != NULL)
    {
        *written = size;
    }

    return ERRCODE_SUCC;
#else
    /* 未开启中断发送能力 */
    return ERRCODE_FAIL;
#endif /* BSP_UART_USE_TX_INT */
}
#endif /* BSP_UART_USE_TX */

#if BSP_UART_USE_TX_DMA
/**
 * @brief 将 bsp 的 DMA 配置转换为 SDK 结构体（内部接口）
 *
 * @param [in]  dma_cfg bsp DMA 配置结构体指针
 * @param [out] sdk_cfg  SDK DMA 配置结构体指针
 */
static void bsp_uart_dma_cfg_fill(const bsp_uart_dma_cfg_t *dma_cfg, uart_write_dma_config_t *sdk_cfg)
{
    sdk_cfg->src_width    = dma_cfg->src_width;
    sdk_cfg->dest_width   = dma_cfg->dest_width;
    sdk_cfg->burst_length = dma_cfg->burst_length;
    sdk_cfg->priority     = dma_cfg->priority;
}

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
                             const bsp_uart_dma_cfg_t *dma_cfg)
{
    int32_t write_count;
    uart_write_dma_config_t sdk_cfg;

    /* 参数合法性检查 */
    if((uart_cfg == NULL) || (buf == NULL) || (size == 0) ||
       (dma_cfg == NULL) || (uart_cfg->bus >= UART_BUS_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    bsp_uart_dma_cfg_fill(dma_cfg, &sdk_cfg);

    write_count = uapi_uart_write_by_dma(uart_cfg->bus, buf, size, &sdk_cfg);
    if((write_count < 0) || ((uint32_t)write_count != size))
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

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
                            const bsp_uart_dma_cfg_t *dma_cfg)
{
    int32_t read_count;
    uart_write_dma_config_t sdk_cfg;

    /* 参数合法性检查 */
    if((uart_cfg == NULL) || (buf == NULL) || (size == 0) ||
       (dma_cfg == NULL) || (uart_cfg->bus >= UART_BUS_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    bsp_uart_dma_cfg_fill(dma_cfg, &sdk_cfg);

    read_count = uapi_uart_read_by_dma(uart_cfg->bus, buf, size, &sdk_cfg);
    if((read_count < 0) || ((uint32_t)read_count != size))
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}
#endif /* BSP_UART_USE_TX_DMA */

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
errcode_t bsp_uart_read(const bsp_uart_cfg_t *uart_cfg, uint8_t *buf, uint32_t size, uint32_t *received)
{
    int32_t read_count;

    /* 参数合法性检查 */
    if((uart_cfg == NULL) || (buf == NULL) || (size == 0) || (uart_cfg->bus >= UART_BUS_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    if(received != NULL)
    {
        *received = 0;
    }

    /* SDK 的 timeout 参数当前未使用，实际由轮询循环读取 */
    read_count = uapi_uart_read(uart_cfg->bus, buf, size, 0);
    if(read_count < 0)
    {
        return ERRCODE_FAIL;
    }

    if(received != NULL)
    {
        *received = (uint32_t)read_count;
    }

    return ((uint32_t)read_count == size) ? ERRCODE_SUCC : ERRCODE_FAIL;
}

/**
 * @brief 注册 UART 接收回调
 *
 * 回调由接收触发条件驱动，运行在中断上下文：不能阻塞、不能做耗时操作。
 * 回调参数中的 buffer 在回调返回后即释放，需要保留数据时必须当场拷贝。
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @param [in] rx_cfg   接收回调配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空、总线号非法或回调为空，ERRCODE_FAIL 失败
 */
errcode_t bsp_uart_register_rx_callback(const bsp_uart_cfg_t *uart_cfg, const bsp_uart_rx_cb_cfg_t *rx_cfg)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if((uart_cfg == NULL) || (rx_cfg == NULL) ||
       (uart_cfg->bus >= UART_BUS_MAX_NUM) || (rx_cfg->callback == NULL))
    {
        return ERRCODE_INVALID_PARAM;
    }

    ret = uapi_uart_register_rx_callback(uart_cfg->bus, rx_cfg->condition, rx_cfg->size, rx_cfg->callback);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 注销 UART 接收回调
 *
 * @param [in] uart_cfg UART 配置结构体指针（使用其中的总线号）
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空或总线号非法
 */
errcode_t bsp_uart_unregister_rx_callback(const bsp_uart_cfg_t *uart_cfg)
{
    /* 参数合法性检查 */
    if((uart_cfg == NULL) || (uart_cfg->bus >= UART_BUS_MAX_NUM))
    {
        return ERRCODE_INVALID_PARAM;
    }

    uapi_uart_unregister_rx_callback(uart_cfg->bus);

    return ERRCODE_SUCC;
}
#endif /* BSP_UART_USE_RX */



