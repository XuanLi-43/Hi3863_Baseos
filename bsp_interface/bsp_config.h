#ifndef __BSP_CONFIG_H__
#define __BSP_CONFIG_H__

/* ---------------------------- UART 配置 ---------------------------- */
#ifndef BSP_USE_UART
    #define BSP_USE_UART         1       /* 是否启用 bsp_uart 1开启, 0关闭 */
#endif

#if BSP_USE_UART
    #define BSP_UART_USE_TX      1       /* 是否启用发送 1开启, 0关闭 */
    #define BSP_UART_USE_TX_INT  1       /* 是否启用中断发送 1开启, 0关闭，依赖发送 */
    #define BSP_UART_USE_RX      1       /* 是否启用接收 1开启, 0关闭 */
    #define BSP_UART_USE_TX_DMA  1       /* 是否启用 DMA 发送 1开启, 0关闭，依赖发送和 SDK DMA 支持 */
    #define BSP_UART_USE_RX_DMA  1       /* 是否启用 DMA 接收 1开启, 0关闭，依赖接收和 SDK DMA 支持 */
#endif /* BSP_USE_UART */

#include "config/bsp_config_uart.h"

#endif /* __BSP_CONFIG_H__ */
