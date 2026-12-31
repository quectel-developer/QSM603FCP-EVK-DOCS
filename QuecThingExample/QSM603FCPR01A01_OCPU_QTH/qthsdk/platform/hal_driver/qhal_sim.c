#include "qhal_sim.h"
#include "qhal_errorCode.h"

oprt_ret Qhal_sim_statusGet(void)
{
    return FALSE;
}

oprt_ret Qhal_sim_imsiGet(char imsi[QHAL_SIM_IMSI_LEN + 1])
{
    strncpy(imsi, "460001234567890", QHAL_SIM_IMSI_LEN + 1);
    return OPRT_OK;
}

oprt_ret Qhal_sim_iccidGet(char iccid[QHAL_SIM_ICCID_LEN + 1])
{
	strncpy(iccid, "00000000000000000000", QHAL_SIM_ICCID_LEN + 1);
    return OPRT_OK;
}

oprt_ret Qhal_sim_phoneNumGet(char phonenum[QHAL_SIM_PHONENUM_LEN + 1])
{
    strncpy(phonenum, "13712345678", QHAL_SIM_PHONENUM_LEN + 1);
    return OPRT_OK;
}
