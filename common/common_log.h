#ifndef __COMMON_LOG_H__
#define __COMMON_LOG_H__

#include "debug/osal_debug.h"

/**
 * @brief 控制 log_debug的打印
 * 为 1 时输出，为 0 时编译为空语句，可安全用于 if 分支。
 */
#ifndef LOG_DEBUG_ENABLE
    #define LOG_DEBUG_ENABLE        0
#endif /* LOG_DEBUG_ENABLE */

/**
 * @brief 为整条日志添加模块前缀。
 *
 * 在包含本头文件前重定义即可，未重定义时保持格式串原样。
 *
 * 示例： #define log_fmt(fmt) "[led] " fmt
 *
 * @param fmt 原始格式串。
 */
#ifndef log_fmt
    #define log_fmt(fmt) fmt
#endif /* log_fmt */

/**
 * @brief 打印错误级别日志。
 *
 * @param fmt 格式串，必须是字符串字面量，并以 "\r\n" 结尾。
 * @param ... 与 fmt 对应的可变参数，可为空。
 */
#define log_err(fmt, ...)       osal_printk("[ERROR] " log_fmt(fmt), ##__VA_ARGS__)

/**
 * @brief 打印告警级别日志。
 *
 * @param fmt 格式串，必须是字符串字面量，并以 "\r\n" 结尾。
 * @param ... 与 fmt 对应的可变参数，可为空。
 */
#define log_warn(fmt, ...)      osal_printk("[WARN] " log_fmt(fmt), ##__VA_ARGS__)

/**
 * @brief 打印信息级别日志。
 *
 * @param fmt 格式串，必须是字符串字面量，并以 "\r\n" 结尾。
 * @param ... 与 fmt 对应的可变参数，可为空。
 */
#define log_info(fmt, ...)      osal_printk("[INFO] " log_fmt(fmt), ##__VA_ARGS__)

/**
 * @brief 打印调试级别日志。
 * 由 LOG_DEBUG_ENABLE 控制：为 1 时输出，为 0 时编译为空语句，可安全用于 if 分支。
 *
 * @param fmt 格式串，必须是字符串字面量，并以 "\r\n" 结尾。
 * @param ... 与 fmt 对应的可变参数，可为空。
 */
#if LOG_DEBUG_ENABLE
    #define log_debug(fmt, ...)     osal_printk("[DEBUG] " log_fmt(fmt), ##__VA_ARGS__)
#else
    #define log_debug(fmt, ...)     do {} while (0)
#endif /* LOG_DEBUG_ENABLE */

/**
 * @brief 续行打印日志，不输出级别前缀。
 *
 * 用于拼接上一条日志，例如打印多段内容到同一行。
 *
 * @param fmt 格式串，必须是字符串字面量。
 * @param ... 与 fmt 对应的可变参数，可为空。
 */
#define log_cont(fmt, ...)      osal_printk(log_fmt(fmt), ##__VA_ARGS__)

#endif /* __COMMON_LOG_H__ */
