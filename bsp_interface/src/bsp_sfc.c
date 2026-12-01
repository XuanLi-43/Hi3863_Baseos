#include "bsp_sfc.h"

/**
 * @brief 初始化 SFC
 *
 * 按配置完成 SPI Flash 读/写类型和映射空间的设置。识别不到 Flash 型号时，
 * SDK 会回退为标准单线读写、512KB 容量继续初始化，本接口按初始化成功处理。
 *
 * @param [in] sfc_cfg SFC 配置结构体指针
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数为空，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_init(const bsp_sfc_cfg_t *sfc_cfg)
{
    errcode_t ret;
    sfc_flash_config_t sfc_flash_cfg;

    /* 参数合法性检查 */
    if(sfc_cfg == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    sfc_flash_cfg.read_type    = sfc_cfg->read_type;
    sfc_flash_cfg.write_type   = sfc_cfg->write_type;
    sfc_flash_cfg.mapping_addr = sfc_cfg->mapping_addr;
    sfc_flash_cfg.mapping_size = sfc_cfg->mapping_size;

    ret = uapi_sfc_init(&sfc_flash_cfg);

    /* 未识别的 flash 已按单线 512KB 配置初始化成功，不作为失败处理 */
    if((ret != ERRCODE_SUCC) && (ret != ERRCODE_SFC_FLASH_NOT_SUPPORT))
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 去初始化 SFC
 */
void bsp_sfc_deinit(void)
{
    uapi_sfc_deinit();
}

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
errcode_t bsp_sfc_read(uint32_t addr, uint8_t *buf, uint32_t size)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if((buf == NULL) || (size == 0))
    {
        return ERRCODE_INVALID_PARAM;
    }

    ret = uapi_sfc_reg_read(addr, buf, size);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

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
errcode_t bsp_sfc_write(uint32_t addr, const uint8_t *buf, uint32_t size)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if((buf == NULL) || (size == 0))
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* SDK 接口未声明 const，实际按只读使用 */
    ret = uapi_sfc_reg_write(addr, (uint8_t *)buf, size);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 擦除 Flash 指定区域
 *
 * @note 不允许在中断中调用；地址和大小需按扇区（4KB）对齐，且只能操作 partition 划分给用户的区域。
 *
 * @param [in] addr 擦除起始地址
 * @param [in] size 擦除字节数
 * @return ERRCODE_SUCC 成功，ERRCODE_INVALID_PARAM 参数非法，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_erase(uint32_t addr, uint32_t size)
{
    errcode_t ret;

    /* 参数合法性检查 */
    if(size == 0)
    {
        return ERRCODE_INVALID_PARAM;
    }

    ret = uapi_sfc_reg_erase(addr, size);
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

/**
 * @brief 擦除整片 Flash
 *
 * @note 不允许在中断中调用；会清除固件本身，仅供产测场景使用。
 *
 * @return ERRCODE_SUCC 成功，ERRCODE_FAIL 失败
 */
errcode_t bsp_sfc_erase_chip(void)
{
    errcode_t ret;

    ret = uapi_sfc_reg_erase_chip();
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}
