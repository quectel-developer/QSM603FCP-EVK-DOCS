#ifndef __QUOS_MQTT_H__
#define __QUOS_MQTT_H__
#include "qhal_socket.h"
#include "qhal_system.h"
#include "quos_errorCode.h"
#include "quos_socket.h"
#include "quos_tools.h"
#include "quos_connect.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /** 
     * @brief : Receive mqtt event callback
     * @param [in] chlFd: channel handle
     * @param [in] event: OPRT_OK on success. Others on error, please refer to quos_errorCode.h
     * @return : none
     * @note : none
     */
    typedef void (*Quos_mqttEventCb_f)(void *chlFd, oprt_ret event);

    /**
     * @brief Callback function type for handling received MQTT messages on subscribed topics
     * @param [in] chlFd Channel handle for the MQTT connection
     * @param [in] topicName MQTT topic name where the message was published
     * @param [in] payload Pointer to the published message payload data
     * @param [in] payloadlen Length of the payload data in bytes
     * @return None
     * @note This callback is invoked automatically when a message is received
     *       on any subscribed topic. The callback should process the message
     *       and return promptly to avoid blocking the MQTT client.
     */
    typedef void (*Quos_mqttPublishRecvCb_f)(void *chlFd, char *topicName, quint8_t *payload, quint16_t payloadlen);

    /**
     * @brief Subscribe operation result callback function
     * @param [in] chlFd MQTT channel handle
     * @param [in] code Operation result code (OPRT_OK on success, error code on failure)
     * @param [in] pkgId Package ID returned by Quos_mqttSubscribe() function
     * @return None
     * @note This callback is invoked when the subscribe operation completes.
     *       The pkgId parameter matches the return value from Quos_mqttSubscribe(),
     *       allowing the application to correlate the callback with the original request.
     */
    typedef void (*Quos_mqttSubscribeCb_f)(void *chlFd, oprt_ret code, quint32_t pkgId);

    /**
     * @brief Initialize MQTT client and establish connection
     * @param [out] chlFdPoint Pointer to store the channel handle for the MQTT connection
     * @param [in] cid Connection identifier
     * @param [in] urlA URL analysis structure containing connection parameters
     * @param [in] ip IP address of the MQTT broker
     * @param [in] sslKey SSL/TLS security key (NULL for non-secure connections)
     * @param [in] eventCB Callback function for MQTT connection events
     * @param [in] pubRecv Callback function for received MQTT messages
     * @return OPRT_OK on success, error code on failure
     * @note This function initializes the MQTT client, establishes the connection,
     *       and sets up the necessary callbacks. It combines initialization and
     *       connection establishment in a single call.
     */
    oprt_ret Quos_mqttInit(void **chlFdPoint,
                           quint8_t cid,
                           Quos_urlAnalyze_t urlA,
                           const char *ip,
                           Quos_connectSslKey_t *sslKey,
                           Quos_mqttEventCb_f eventCB,
                           Quos_mqttPublishRecvCb_f pubRecv);

    /**
     * @brief Delete an MQTT connection
     * @param [in] chlFd Channel handle
     * @return None
     * @note This function deinitializes and closes the MQTT connection
     */
    void Quos_mqttDeinit(void *chlFd);

    /**
     * @brief Establish an MQTT connection to a broker
     * @param [in] chlFd Channel handle for the MQTT connection (from Quos_mqttInit)
     * @param [in] clientID Client identifier for the MQTT connection
     * @param [in] username Username for authentication (can be NULL if not required)
     * @param [in] password Password for authentication (can be NULL if not required)
     * @param [in] keepAlive Keep-alive interval in seconds (0 to disable)
     * @return OPRT_OK on success, error code on failure
     * @note This function establishes a connection to an MQTT broker using the
     *       previously initialized channel. The connection parameters must
     *       match the broker's requirements.
     */
    oprt_ret Quos_mqttConnect(void *chlFd,
                              const char *clientID,
                              const char *username,
                              const char *password,
                              quint16_t keepAlive);

    /**
     * @brief Subscribe to one or more MQTT topics
     * @param [in] chlFd Channel handle for the MQTT connection
     * @param [in] topicCallbackCount Number of topics to subscribe to
     * @param [in] topicString Array of topic names to subscribe to
     * @param [in] requestedQoSs Array of QoS levels for each topic (0, 1, or 2)
     * @param [in] subscribeCB Callback function for subscribe result notification (can be NULL)
     * @return Package ID (non-zero) on success, error code on failure
     * @note This function subscribes to multiple topics in a single request.
     *       Each topic in the topicString array will be subscribed with the
     *       corresponding QoS level from the requestedQoSs array.
     *       The return value is the package ID for the subscribe operation,
     *       which will be passed to the subscribe callback function.
     */
    oprt_ret Quos_mqttSubscribe(void *chlFd, quint8_t topicCallbackCount, char *topicStrings[], quint8_t requestedQoSs[], Quos_mqttSubscribeCb_f subscribeCB);

    /**
     * @brief Publish a message to the MQTT server
     * @param [in] chlFd Channel handle
     * @param [in] topic MQTT topic
     * @param [in] qos MQTT QoS level (0, 1, or 2)
     * @param [in] buf Send data buffer
     * @param [in] bufLen Send data length
     * @param [in] recvCB Callback function for receiving replies
     * @param [in] isAck Whether it is a reply packet
     * @return OPRT_OK on success, error code on failure
     * @note This function publishes a message to the specified MQTT topic
     */
    oprt_ret Quos_mqttPublish(const void *chlFd, char *topic, qint32_t qos, void *buf, quint16_t bufLen, Quos_socketRecvNodeCb_f recvCB, qbool isAck);

    /**
     * @brief Parse an incoming MQTT PUBLISH packet and extract its header fields and payload
     * @param [out] dup       Pointer to store the DUP flag (0 = first attempt, 1 = retransmission)
     * @param [out] qos       Pointer to store the QoS level (0, 1, or 2)
     * @param [out] retained  Pointer to store the RETAIN flag (0 = not retained, 1 = retained)
     * @param [out] packetid  Pointer to store the Packet Identifier (valid only for QoS 1/2)
     * @param [out] topic     Buffer to receive the topic string (must be pre-allocated by caller)
     * @param [in]  topicMaxLen Maximum length of the topic buffer (including terminating '\0')
     * @param [out] payload   Pointer to store the pointer to the payload data inside the input buffer
     * @param [out] payloadlen Pointer to store the length of the payload in bytes
     * @param [in]  buf       Raw MQTT packet buffer to parse
     * @param [in]  bufLen    Length of the raw packet buffer in bytes
     * @return OPRT_OK on successful parse; otherwise an error code defined in quos_errorCode.h
     * @note The returned topic string is always NUL-terminated. The payload pointer points
     *       directly into the supplied buffer (no extra copy is made).
     */
    oprt_ret Quos_mqttPublishParse(qbool *dup, quint8_t *qos, qbool *retained, quint16_t *packetid, char topic[], quint16_t topicMaxLen,
                                   quint8_t **payload, quint16_t *payloadlen, const quint8_t *buf, quint16_t bufLen);

#ifdef __cplusplus
}
#endif

#endif /* __QUOS_MQTT_H__ */
