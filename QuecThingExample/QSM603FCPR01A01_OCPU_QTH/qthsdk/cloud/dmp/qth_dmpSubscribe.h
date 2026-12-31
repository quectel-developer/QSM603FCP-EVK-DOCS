/**
 * @file qth_dmpSubscribe.h
 * @version 0.0.1
 * @date 2023.03.07
 * @brief The implements of DMP (Device Management Platform) topic subscribe.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QTH_DMPSUBSCRIBE_H__
#define __QTH_DMPSUBSCRIBE_H__

#include "qhal_types.h"
#include "qth_cmdId.h"

#ifdef __cplusplus
extern "C"
{
#endif
    /**
     * @brief Callback function type for handling received MQTT messages.
     * @param [in] topicName: MQTT topic name where message was received.
     * @param [in] payload: Pointer to received message payload data.
     * @param [in] payloadLen: Length of payload data in bytes.
     */
    typedef void (*Qth_dmpSubscribeTopicRecvCb_f)(char *topicName, quint8_t *payload, quint16_t payloadLen);

#if (1 == CONFIG_CLOUD_ENABLE_DMPUSRTOPIC)
    /**
     * @brief Build user-defined MQTT topic string.
     * @param [in] identity: User-defined identity string for topic generation.
     * @param [in] isRrpc: Flag indicating whether to build RRPC topic.
     * @param [out] topicBuffer: Buffer to store the generated topic string.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     * @note The topicBuffer must have sufficient space: at least 32 + strlen(identity) bytes
     */
    oprt_ret Qth_dmpSubscribeUsrTopicBuild(const char *identity, qbool isRrpc, char topicBuffer[]);

    /**
     * @brief Subscribe to MQTT topic with specified callback.
     * @param [in] topicName: MQTT topic name to subscribe to.
     * @param [in] recvCb: Callback function for received messages.
     * @param [in] qos: MQTT QoS level (0, 1, or 2).
     * @return Package ID for the subscribe operation.
     *         - 0: Successfully added to queue
     *         - >0: subscribe success
     *         - <0: Error code, please refer to qth_errorCode.h
     */
    oprt_ret Qth_dmpSubscribeUsrTopicAdd(char *topicName, Qth_dmpSubscribeTopicRecvCb_f recvCb, quint8_t qos);

    /**
     * @brief Register MQTT topic to internal table without auto-subscribing.
     * @param [in] topicName: MQTT topic name to register.
     * @param [in] recvCb: Callback function for received messages.
     * @param [in] qos: MQTT QoS level (0, 1, or 2).
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     * @note This function only registers the topic to internal table. 
     *       The actual MQTT subscription will be sent when calling Qth_dmpSubscribe() 
     *       if the topic's autoSubscribe flag is set to TRUE.
     */
    oprt_ret Qth_dmpSubscribeTopicSet(const char *topicName, Qth_dmpSubscribeTopicRecvCb_f recvCb, quint8_t qos);
#endif /* CONFIG_CLOUD_ENABLE_DMPUSRTOPIC */

    /**
     * @brief Build MQTT topic string from template.
     * @param [in] topicTpl: Template string for topic generation.
     * @param [out] topicBuffer: Buffer to store the generated topic string.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_dmpSubscribeTopicBuild(const char *topicTpl, char topicBuffer[], quint32_t topicBufferLen);

    /**
     * @brief Clear all subscribed MQTT topics.
     */
    void Qth_dmpSubscribeTopicClear(void);

    /**
     * @brief Get MQTT topic string for specified command.
     * @param [in] cmd: Command ID for which to retrieve the topic.
     * @return Pointer to the topic string if found, NULL otherwise.
     */
    char *Qth_dmpSubscribeTopicGet(Qth_cmdId_e cmd);

    /**
     * @brief Handle received MQTT message.
     * @param [in] chlFd: Channel file descriptor for the MQTT connection.
     * @param [in] topicName: MQTT topic name where message was received.
     * @param [in] payload: Pointer to received message payload data.
     * @param [in] payloadLen: Length of payload data in bytes.
     */
    void Qth_dmpSubscribeRecv(void *chlFd, char *topicName, quint8_t *payload, quint16_t payloadLen);

    /**
     * @brief Subscribe to MQTT topics.
     * @return OPRT_OK on success. Others on error, please refer to qth_errorCode.h.
     */
    oprt_ret Qth_dmpSubscribe(void);

#ifdef __cplusplus
}
#endif

#endif /* __QTH_DMPSUBSCRIBE_H__ */