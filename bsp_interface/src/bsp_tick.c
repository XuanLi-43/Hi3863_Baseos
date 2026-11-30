#include "bsp_tick.h"

void bsp_tick_init(void)
{
    uapi_systick_init();
}

void bsp_tick_deinit(void)
{
    uapi_systick_deinit();
}

errcode_t bsp_tick_count_clear(void)
{
    errcode_t ret;

    ret = uapi_systick_count_clear();
    if(ret != ERRCODE_SUCC)
    {
        return ERRCODE_FAIL;
    }

    return ERRCODE_SUCC;
}

uint64_t bsp_tick_get_time_count(bsp_tick_unit_t unit)
{
    uint64_t time_count;

    switch(unit)
    {
        case us: 
        time_count = uapi_systick_get_us();
        break;

        case ms:
        time_count = uapi_systick_get_ms();
        break;

        case s: 
        time_count = uapi_systick_get_s();
        break;
    }

    return time_count;
}

errcode_t bsp_tick_set_delay(bsp_tick_unit_t unit, uint64_t delay_count)
{
    errcode_t ret;

    switch(unit)
    {
        case us:
        ret = uapi_systick_delay_us(delay_count);
        if(ret != ERRCODE_SUCC)
        {
            return ERRCODE_FAIL;
        }
        break;

        case ms:
        ret = uapi_systick_delay_ms(delay_count);
        if(ret != ERRCODE_SUCC)
        {
            return ERRCODE_FAIL;
        }
        break;

        case s:
        ret = uapi_systick_delay_s(delay_count);
        if(ret != ERRCODE_SUCC)
        {
            return ERRCODE_FAIL;
        }
        break;
    }

    return ERRCODE_SUCC;
}