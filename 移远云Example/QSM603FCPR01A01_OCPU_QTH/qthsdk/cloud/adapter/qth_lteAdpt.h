/**
 * @file qth_lteAdpt.h
 * @brief LTE Adapter Interface Definitions
 *
 * This header file defines the interfaces for LTE adapter, providing functions
 * to access cellular network information and SIM card data.
 *
 * @version 0.0.1
 * @date 2025.11.11
 *
 * @copyright Copyright (c) 2023 [Company Name]. All rights reserved.
 */
#ifndef __QTH_LTEADPT_H__
#define __QTH_LTEADPT_H__

#include "qhal_types.h"
#include "qhal_cell.h"
#include "qhal_sim.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Callback function type for getting cellular network information
     *
     * This callback function is used to retrieve information about the current
     * serving cell and neighboring cells.
     *
     * @param[in,out] sinfo Pointer to store primary service area information
     * @param[in,out] ninfo Pointer to array to store neighboring cell information
     * @param[in] ncount Number of neighboring cells to retrieve
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_lteAdptGetCellCb_f)(Qhal_cellServing_t *sinfo, Qhal_cellNeighbor_t (*ninfo)[QHAL_CELL_MAX_NEIGHBOR_NUM], quint32_t ncount);

    /**
     * @brief Callback function type for getting SIM card IMSI
     *
     * This callback function is used to retrieve the International Mobile
     * Subscriber Identity (IMSI) stored on the SIM card.
     *
     * @param[in,out] imsi Buffer to store IMSI string (size: QHAL_SIM_IMSI_LEN + 1)
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_lteAdptGetImsiCb_f)(char imsi[QHAL_SIM_IMSI_LEN + 1]);

    /**
     * @brief Callback function type for getting SIM card ICCID
     *
     * This callback function is used to retrieve the Integrated Circuit Card
     * Identifier (ICCID) of the SIM card.
     *
     * @param[in,out] iccid Buffer to store ICCID string (size: QHAL_SIM_ICCID_LEN + 1)
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_lteAdptGetIccidCb_f)(char iccid[QHAL_SIM_ICCID_LEN + 1]);

    /**
     * @brief Callback function type for getting SIM card phone number
     *
     * This callback function is used to retrieve the phone number associated
     * with the SIM card (MSISDN).
     *
     * @param[in,out] phoneNum Buffer to store phone number string (size: QHAL_SIM_PHONENUM_LEN + 1)
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_lteAdptGetPhoneNumCb_f)(char phoneNum[QHAL_SIM_PHONENUM_LEN + 1]);

    /**
     * @brief Callback function type for getting LTE RSSI
     *
     * This callback function is used to retrieve the received signal strength
     * indicator (RSSI) of the current LTE connection.
     *
     * @param[in,out] rssi Pointer to store RSSI value
     * @return OPRT_OK on success, otherwise an error code
     */
    typedef oprt_ret (*Qth_lteAdptGetRssiCb_f)(qint8_t *rssi);

    /**
     * @brief Register LTE adapter callback functions
     *
     * This function registers the callback functions used by the LTE adapter
     * to retrieve cellular network and SIM card information.
     *
     * @param[in] cellCb Callback function for getting cellular network information
     * @param[in] imsiCb Callback function for getting SIM card IMSI
     * @param[in] iccidCb Callback function for getting SIM card ICCID
     * @param[in] phoneNumCb Callback function for getting SIM card phone number
     * @param[in] getRssiCb Callback function for getting LTE RSSI
     * @return OPRT_OK on success, otherwise an error code
     */
    oprt_ret Qth_lteAdptSetCB(Qth_lteAdptGetCellCb_f cellCb, Qth_lteAdptGetImsiCb_f imsiCb, Qth_lteAdptGetIccidCb_f iccidCb, Qth_lteAdptGetPhoneNumCb_f phoneNumCb, Qth_lteAdptGetRssiCb_f getRssiCb);

    /**
     * @brief Set lte network status
     * 
     * This function sets the status of a BLE connection.
     * 
     * @param status Status code
     *         - OPRT_OK: connect success
     *         - Other error codes: connect failed
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Status set successfully
     *         - Other error codes: Set failed
     */
    oprt_ret Qth_lteAdptSetStatus(oprt_ret status);


#ifdef __cplusplus
}
#endif

#endif /* __QTH_LTEADPT_H__ */
