/**
 * @file qth_nearMgr.h
 * @brief Near-Field Communication Manager Header File
 * @version 0.0.1
 * @date 2025.11.11
 *
 * This file defines the interface for the near-field communication manager, which is used
 * to manage near-field client connections, authentication, and data encryption/decryption functions.
 */
#ifndef __QTH_NEARMGR_H__
#define __QTH_NEARMGR_H__

#include "qth_config.h"
#include "qth_sendMgr.h"   /**< Data sending management functions and structures */
#include "qhal_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief Macro definition for maximum number of clients
 *
 * Defines the maximum number of clients supported by the near-field manager
 */
#define QTH_NEARMGR_CLIENT_MAX_COUNT 5

/**
 * @brief Macro definition for random number size
 *
 * Defines the byte length of random numbers used in near-field communication
 */
#define QTH_NEARMGR_RANDOM_SIZE (16)

    /**
     * @brief BLE binding level enumeration
     *
     * Defines the binding level types for BLE devices
     */
    typedef enum
    {
        QTH_BLE_BINDING_LEVEL_COMMON = 1, /**< Common binding level */
        QTH_BLE_BINDING_LEVEL_RESET = 2,  /**< Reset binding level */
    } Qth_bleBindingLevel_e;

    /**
     * @brief BLE unbinding type enumeration
     *
     * Defines the unbinding types for BLE devices
     */
    typedef enum
    {
        QTH_BLE_UNBINDING_LEVEL_ID = 1,       /**< Unbind by ID */
        QTH_BLE_UNBINDING_RESET_TOKEN_ID = 2, /**< Unbind by reset token */
        QTH_BLE_UNBINDING_RANDOM_ID = 3,      /**< Unbind by random number */
    } Qth_bleUnbinding_e;

    /**
     * @brief Client information structure
     *
     * Stores connection information, authentication status, and encryption-related data for near-field communication clients
     */
    typedef struct
    {
        void *chlFd;                                      /**< Channel file descriptor */
        quint8_t tmp_random[QTH_NEARMGR_RANDOM_SIZE + 1]; /**< Temporary random number buffer */
        quint8_t random[QTH_NEARMGR_RANDOM_SIZE + 1];     /**< Random number buffer */
        quint8_t authkey[QTH_BINDINGKEY_SIZE + 1];        /**< Authentication key */
        void *hbTimer;                                    /**< Heartbeat timer */
        quint32_t timeout;                                /**< Timeout period */
        qbool isLogin;                                    /**< Login status flag */
        quint16_t pkgId;                                  /**< Package ID for tracking requests */
        quint8_t authKeyType;                             /**< Auth type: 1-owner(bindingkey/bindcode), 2-sharer(sharesign) */
        qint32_t bindcodeSortId;                          /**< Sort id of the bindcode used to login, -1 means none */
    } Qth_clientInfo_t;

    /**
     * @brief Add a near-field client
     *
     * Add a new near-field communication client to the management list
     *
     * @param chlFd Channel file descriptor identifying the client connection
     * @return Operation result
     * @retval OPRT_OK Success
     * @retval OPRT_EXCEED_UPPER_LIMIT Client count reached upper limit
     */
    oprt_ret Qth_nearMgrAddClient(void *chlFd);

    /**
     * @brief Delete a near-field client
     *
     * Remove the specified near-field communication client from the management list
     *
     * @param chlFd Channel file descriptor identifying the client connection to be deleted
     * @return Operation result
     */
    oprt_ret Qth_nearMgrDelClient(void *chlFd);

    /**
     * @brief Get client information
     *
     * Get the client information structure pointer corresponding to the channel file descriptor
     *
     * @param chlFd Channel file descriptor
     * @return Client information structure pointer, or NULL if not exist
     */
    Qth_clientInfo_t *Qth_nearMgrGetClient(void *chlFd);

    /**
     * @brief Get client status
     *
     * Check if the client of the specified channel exists and has logged in
     *
     * @param chlFd Channel file descriptor
     * @return Client status
     * @retval TRUE Client exists and has logged in
     * @retval FALSE Client does not exist or has not logged in
     */
    qbool Qth_nearMgrGetClientStatus(void *chlFd);

    /**
     * @brief Get free client count
     *
     * Query the current number of available client slots
     *
     * @return Number of free clients
     */
    quint8_t Qth_nearMgrGetClientFreeCount(void);

    /**
     * @brief Get online client list
     *
     * Get the list of currently online clients
     *
     * @param chlFd Output parameter, array to store channel file descriptors of online clients
     * @param maxSize Maximum size of the output array
     * @return Number of online clients stored in the output array
     */
    quint32_t Qth_nearMgrGetClientOnlineList(void *chlFd[], quint32_t maxSize);

    /**
     * @brief Encrypt payload data
     *
     * Encrypt the transmitted payload data
     *
     * @param chlAttr Pointer to channel attribute structure
     * @param srcData Source data pointer
     * @param srcDataLen Source data length
     * @param encryptDataLen Output parameter, encrypted data length
     * @return Encrypted data pointer, or NULL if encryption fails
     */
    quint8_t *Qth_nearMgrEncryptPayload(void *chlFd, quint8_t *srcData, quint32_t srcDataLen, quint32_t *encryptDataLen);

    /**
     * @brief Decrypt payload data
     *
     * Decrypt the received encrypted payload data
     *
     * @param chlAttr Pointer to channel attribute structure
     * @param srcData Encrypted data pointer
     * @param srcDataLen Encrypted data length
     * @return Decrypted data length, or 0 if decryption fails
     */
    quint32_t Qth_nearMgrDecryptPayload(void *chlFd, quint8_t *srcData, quint32_t srcDataLen);

    /**
     * @brief Refresh client heartbeat
     *
     * Update the heartbeat timer of the specified client to avoid timeout disconnection
     *
     * @param chlFd Channel file descriptor
     */
    void Qth_nearMgrHeartbeatRefresh(void *chlFd);

    /**
     * @brief Send reset notification
     *
     * Send a reset notification to all connected clients
     *
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Initialization successful
     *         - Other error codes: Initialization failed with specific error
     */
    oprt_ret Qth_nearMgrSendRstNotify(void);

    /**
     * @brief Send TTLV-formatted data
     *
     * Send TTLV-formatted data to the specified client
     *
     * @param chlFd Channel file descriptor
     * @param mode Send mode (Qth_sendMode_e)
     * @param cmd Command ID
     * @param pkgId Package ID
     * @param ttlvHead Pointer to TTLV header structure
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Data sent successfully
     *         - Other error codes: Data send failed with specific error
     */
    oprt_ret Qth_nearSendTtlv(void *chlFd, Qth_sendMode_e mode, quint16_t cmd, quint16_t pkgId, void *ttlvHead);

    /**
     * @brief Send hex-formatted data
     *
     * Send hex-formatted data to the specified client
     *
     * @param chlFd Channel file descriptor
     * @param mode Send mode (Qth_sendMode_e)
     * @param cmd Command ID
     * @param pkgId Package ID
     * @param payload Pointer to payload data
     * @param payloadLen Payload data length
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Data sent successfully
     *         - Other error codes: Data send failed with specific error
     */
    oprt_ret Qth_nearSendHex(void *chlFd, Qth_sendMode_e mode, quint16_t cmd, quint16_t pkgId, quint8_t *payload, quint16_t payloadLen);

    /**
     * @brief Initialize near-field manager
     *
     * Initialize related resources and parameters of the near-field communication manager
     *
     * @return oprt_ret Operation result code
     *         - OPRT_OK: Initialization successful
     *         - Other error codes: Initialization failed with specific error
     */
    oprt_ret Qth_nearMgrInit(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_NEARMGR_H__ */
