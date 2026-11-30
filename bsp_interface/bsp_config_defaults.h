#ifndef __BSP_CONFIG_DEFAULTS_H__
#define __BSP_CONFIG_DEFAULTS_H__

#include "bsp_config.h"

/*
 * 配置默认值推导
 *
 * bsp_config.h 中未手动指定的开关，这里依据 SDK 的 CONFIG_xxx 自动推导。
 * 手动指定（取消 bsp_config.h 中对应行的注释）时以手动值为准。
 */

/* ---------------------------- UART ---------------------------- */

#if BSP_USE_UART

#ifndef BSP_UART_USE_TX
#if defined(CONFIG_UART_SUPPORT_TX)
    #define BSP_UART_USE_TX             1
#else
    #define BSP_UART_USE_TX             0
#endif
#endif

#ifndef BSP_UART_USE_TX_INT
#if BSP_UART_USE_TX && defined(CONFIG_UART_SUPPORT_TX_INT)
    #define BSP_UART_USE_TX_INT         1
#else
    #define BSP_UART_USE_TX_INT         0
#endif
#endif

#ifndef BSP_UART_USE_RX
#if defined(CONFIG_UART_SUPPORT_RX)
    #define BSP_UART_USE_RX             1
#else
    #define BSP_UART_USE_RX             0
#endif
#endif

#ifndef BSP_UART_USE_TX_DMA
#if BSP_UART_USE_TX && defined(CONFIG_UART_SUPPORT_DMA)
    #define BSP_UART_USE_TX_DMA         1
#else
    #define BSP_UART_USE_TX_DMA         0
#endif
#endif

#ifndef BSP_UART_USE_RX_DMA
#if BSP_UART_USE_RX && defined(CONFIG_UART_SUPPORT_DMA)
    #define BSP_UART_USE_RX_DMA         1
#else
    #define BSP_UART_USE_RX_DMA         0
#endif
#endif

#endif /* BSP_USE_UART */

#endif /* __BSP_CONFIG_DEFAULTS_H__ */
