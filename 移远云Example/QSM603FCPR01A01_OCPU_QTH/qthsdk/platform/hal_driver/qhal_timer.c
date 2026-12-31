#include "qhal_timer.h"
#include "qhal_errorCode.h"

oprt_ret Qhal_timer_init(Qhal_timerNum_e timer_id, Qhal_timerCfg_t *cfg)
{
    UNUSED(timer_id);
    UNUSED(cfg);
    return OPRT_OK;
}

oprt_ret Qhal_timer_start(Qhal_timerNum_e timer_id, quint32_t us)
{
    UNUSED(timer_id);
    UNUSED(us);
    return OPRT_OK;
}

oprt_ret Qhal_timer_stop(Qhal_timerNum_e timer_id)
{
    UNUSED(timer_id);
    return OPRT_OK;
}

oprt_ret Qhal_timer_deinit(Qhal_timerNum_e timer_id)
{
    UNUSED(timer_id);
    return OPRT_OK;
}

