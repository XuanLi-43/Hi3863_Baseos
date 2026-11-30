#ifndef __BSP_TICK_H__
#define __BSP_TICK_H__

#include "pinctrl.h"
#include "systick.h"

typedef enum bsp_tick_unit
{
    us,

    ms,

    s,

}bsp_tick_unit_t;

void bsp_tick_init(void);

void bsp_tick_deinit(void);

errcode_t bsp_tick_count_clear(void);

uint64_t bsp_tick_get_time_count(bsp_tick_unit_t unit);

errcode_t bsp_tick_set_delay(bsp_tick_unit_t unit, uint64_t delay_count);

#endif /* __BSP_TICK_H__ */

