#include "qhal_watchdog.h"
#include "qhal_errorCode.h"

oprt_ret Qhal_watchdog_init(Qhal_wdogCfg_t *cfg)
{
    UNUSED(cfg);
    return OPRT_OK;
}

oprt_ret Qhal_watchdog_deinit(void)
{
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_watchdog_refresh(void)
{
    return OPRT_NOT_SUPPORTED;
}
