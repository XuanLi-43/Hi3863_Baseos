#ifndef __BSP_SFC_H__
#define __BSP_SFC_H__

#include "pinctrl.h"
#include "sfc.h"

typedef struct bsp_sfc_cfg                               /* SFC 初始化配置 */
{
    sfc_read_if_t       read_type;                       /* 读操作 SPI 类型，如 FAST_READ_QUAD_OUTPUT */

    sfc_write_if_t      write_type;                      /* 写操作 SPI 类型，如 PAGE_PROGRAM */

    uint32_t            mapping_addr;                    /* Flash 映射基地址，对应 Flash 0 地址，需在 SFC 内部总线空间，仅高 16 位有效 */

    uint32_t            mapping_size;                    /* 映射大小，格式为 64KB * 2^n，超出 Flash 实际大小时按实际大小处理 */

} bsp_sfc_cfg_t;

/**
 * @brief 初始化 SFC
 *
 * 按配置完成 SPI Flash 读/写类型和映射空间的设置。识别不到 Flash 型号时，
 * SDK 会回退为标准单线读写、512KB 容量继续初始化，本接口按初始化成功处理。
 *
 * 使用示例：
 * @code
 * static const bsp_sfc_cfg_t cfg = {
 *     .read_type    = FAST_READ_QUAD_OUTPUT,
 *     .write_type   = PAGE_PROGRAM,
 *     .mapping_addr = 0x200000,
 *     .mapping_size = 0x800000,
 * };
 * bsp_sfc_init(&cfg);
 *
 * uint8_t buf[64];
 * bsp_sfc_read(0x1000, buf, sizeof(buf));                // 读
 * bsp_sfc_erase(0x1000, 0x1000);                         // 擦除 4KB 扇区
 * bsp_sfc_write(0x1000, buf, sizeof(buf));               // 写
 * @endcode
 *
 * @param [in] sfc_cfg SFC 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_init(const bsp_sfc_cfg_t *sfc_cfg);

/**
 * @brief 去初始化 SFC
 */
void bsp_sfc_deinit(void);

/**
 * @brief 读 Flash 数据
 *
 * @note 不允许在中断中调用；只能操作 partition 划分给用户的区域，避免破坏固件。
 *
 * @param [in]  addr Flash 起始地址
 * @param [out] buf  接收数据缓冲区指针
 * @param [in]  size 读取字节数
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_read(uint32_t addr, uint8_t *buf, uint32_t size);

/**
 * @brief 写 Flash 数据
 *
 * @note 不允许在中断中调用；写入前需先擦除对应扇区，且只能操作 partition 划分给用户的区域。
 *
 * @param [in] addr Flash 起始地址
 * @param [in] buf  待写入数据指针
 * @param [in] size 写入字节数
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_write(uint32_t addr, const uint8_t *buf, uint32_t size);

/**
 * @brief 擦除 Flash 指定区域
 *
 * @note 不允许在中断中调用；地址和大小需按扇区（4KB）对齐，且只能操作 partition 划分给用户的区域。
 *
 * @param [in] addr 擦除起始地址
 * @param [in] size 擦除字节数
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_erase(uint32_t addr, uint32_t size);

/**
 * @brief 擦除整片 Flash
 *
 * @note 不允许在中断中调用；会清除固件本身，仅供产测场景使用。
 *
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_erase_chip(void);

#endif /* __BSP_SFC_H__ */
