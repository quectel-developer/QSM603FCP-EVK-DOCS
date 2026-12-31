/*************************************************************************
 * @version : 0.0.1
 * @date : 2023.03.03
 * @brief : the implements of log
 * @copyright : Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 *************************************************************************/
#ifndef __QUOS_LOG_H__
#define __QUOS_LOG_H__
#include "qhal_types.h"
#include "qhal_mutex.h"
#include "qhal_log.h"
#include "qhal_memory.h"
#include "qthsdk_config.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define LL_OFF 	(0X07) /* Close all logs */
#define LL_FAIL (0X06) /* An error that will cause the program to exit or more */
#define LL_ERR 	(0X05) /* An error occurs that does not cause the program to exit or more */
#define LL_WARN (0X04) /* The warning level is incorrect or higher */
#define LL_INFO (0X03) /* The coarse granularity level is log or higher */
#define LL_DBG 	(0X02) /* The fine-granularity level is log or higher */
#define LL_DUMP (0X01) /* dump data, used only for Quos_logHexDump/Quos_logHexDump16 printing */

#ifndef QUOS_LOGL
#define QUOS_LOGL LL_DBG
#endif
#ifndef CONFIG_KERNEL_ENABLE_LOG_HOOK
#define CONFIG_KERNEL_ENABLE_LOG_HOOK 0
#endif

/* Number of log consumer callback slots (currently: BLE / WiFi) */
#ifndef QUOS_LOG_CB_CNT
#define QUOS_LOG_CB_CNT 2
#endif
#ifndef CONFIG_KERNEL_ENABLE_LOG_ASSERT
#define CONFIG_KERNEL_ENABLE_LOG_ASSERT 0
#endif

#if (1 == CONFIG_KERNEL_ENABLE_TELEMETRY)
/**
 * @brief BLE 日志类型
 */
typedef enum
{
	QTH_BLE_LOG_TYPE_TXT =1,
	QTH_BLE_LOG_TYPE_RAW= 2,
} Qth_bleLogType_e;
#endif

typedef void (*Quos_logPrintfCb)(qint8_t level, const char *typeString, const void *buff, quint32_t buffLen);

	/**
	 * @brief Initializes the Quos logging system.
	 *
	 * This function sets up the necessary resources and configurations required for the logging system to operate.
	 * It should be called before any other logging functions are used.
	 *
	 * @return oprt_ret Returns OPRT_OK on successful initialization, or an error code on failure.
	 */
	oprt_ret Quos_logInit(void);

	/**
	 * @brief Serialized BLE notify send helper.
	 *
	 * This API serializes all BLE notify sends through a global mutex to avoid
	 * concurrent notify collisions across modules.
	 *
	 * @param conn_idx BLE connection index.
	 * @param len Notify payload length.
	 * @param buf Notify payload buffer.
	 * @param att_idx Characteristic attribute index.
	 * @return oprt_ret Send result from HAL.
	 */
	oprt_ret Quos_bleSendNtfSerialized(quint8_t conn_idx, quint32_t len, const quint8_t *buf, quint16_t att_idx);

	/**
	 * @brief Serialized BLE notify send for business data with higher priority hint.
	 *
	 * This API updates an internal business-send timestamp so log BLE task can
	 * defer log uploading briefly and prioritize business data.
	 */
	oprt_ret Quos_bleBizSendNtfSerialized(quint8_t conn_idx, quint32_t len, const quint8_t *buf, quint16_t att_idx);

	/**
	 * @brief Prints log information according to the specified format.
	 *
	 * This function filters logs based on the log level, acquires the mutex for thread safety, constructs the log information,
	 * and outputs it. It supports custom log output callbacks and ensures that the log output does not exceed the maximum length.
	 *
	 * @param typeStr The string representing the log type.
	 * @param level The log level.
	 * @param funName The name of the function where the log is located.
	 * @param line The line number where the log is located.
	 */
	void quos_logPrint(qint8_t level, const char *typeString, const char *funName, qint32_t line, const char *format, ...);

	/**
	 * @brief Dump log information and data in a specific format.
	 *
	 * This function prints log information and binary data in a specific format based on the log level and type.
	 * It checks if the current log level meets the output criteria, initializes the mutex if not already initialized,
	 * and then prints the log information and data in a loop, formatting the data as 8-bit or 16-bit hexadecimal values.
	 *
	 * @param dat Pointer to the binary data to be printed.
	 * @param datLen Length of the binary data.
	 * @param size Data size, currently supports 8-bit or 16-bit.
	 */
	void quos_logDump(qint8_t level, const char *typeString, const char *funName, qint32_t line, const char *head, const void *dat, quint32_t datLen, quint8_t size);

	/**
	 * @brief Define a macro for logging messages
	 *
	 * This macro simplifies the logging process by encapsulating the call to the actual logging function.
	 * The macro uses a do-while loop to ensure that it can be used as a single statement in the code,
	 * preventing potential issues with statement parsing.
	 *
	 * @param TYPE The type of log, typically used to identify the source or purpose of the log
	 * @param LEVEL The log level, indicating the importance or severity of the log
	 * @param format The format string for the log message, describing the structure of the log information
	 * @param ... Variable arguments list, containing the values for the format specifiers in the format string
	 */
#define Quos_logPrintf(TYPE, LEVEL, format, ...)                                        \
	do                                                                                  \
	{                                                                                   \
		if (LEVEL >= TYPE && LEVEL >= QUOS_LOGL)                                        \
		{                                                                               \
			quos_logPrint(LEVEL, #TYPE, __FUNCTION__, __LINE__, format, ##__VA_ARGS__); \
		}                                                                               \
	} while (0)

/**
 * Quos_logHexDump macro definition
 *
 * This macro is used to print the hexadecimal dump of data in a formatted way
 * It captures the type of log, log level, function name, line number, data label, data content, and data length, and passes these parameters to the quos_logDump function for processing
 * The macro uses the do-while(0) structure to ensure that the macro definition can be safely used in any context, avoiding the expansion of the macro across multiple lines and causing syntax errors
 *
 * @param TYPE The type of log, represented as a string
 * @param LEVEL The log level
 * @param HEAD The label for the data
 * @param DAT Pointer to the data content
 * @param DATLEN The length of the data
 */
#define Quos_logHexDump(TYPE, LEVEL, HEAD, DAT, DATLEN)                               \
	do                                                                                \
	{                                                                                 \
		if (LEVEL >= TYPE && LEVEL >= QUOS_LOGL)                                      \
		{                                                                             \
			quos_logDump(LEVEL, #TYPE, __FUNCTION__, __LINE__, HEAD, DAT, DATLEN, 8); \
		}                                                                             \
	} while (0)

/**
 * @brief A macro to log data in hexadecimal format with 16-byte width.
 *
 * This macro logs the provided data in a hexadecimal format, capturing the
 * type, level, and context information along with the function name and line number
 * where the macro is invoked. It internally calls the `quos_logDump` function
 * to perform the actual logging.
 *
 * @param TYPE The type of log entry (e.g., "INFO", "DEBUG").
 * @param LEVEL The severity level of the log (e.g., LOG_ERROR, LOG_WARNING).
 * @param HEAD A header or additional context for the log message.
 * @param DAT A pointer to the data buffer that needs to be logged.
 * @param DATLEN The length of the data buffer in bytes.
 */
#define Quos_logHexDumpU16(TYPE, LEVEL, HEAD, DAT, DATLEN)                             \
	do                                                                                 \
	{                                                                                  \
		if (LEVEL >= TYPE && LEVEL >= QUOS_LOGL)                                       \
		{                                                                              \
			quos_logDump(LEVEL, #TYPE, __FUNCTION__, __LINE__, HEAD, DAT, DATLEN, 16); \
		}                                                                              \
	} while (0)

	/**
	 * Converts a 64-bit integer to a string and returns it. This function is primarily used for logging 64-bit integers.
	 *
	 * @param num The 64-bit integer to be converted to a string.
	 * @return Returns a pointer to a static character array containing the converted string.
	 *
	 * Note: This function uses a static character array to store the converted string, which may be overwritten by subsequent calls.
	 *       Therefore, it is not recommended to use this function in scenarios where multiple threads access it simultaneously.
	 */
	char *Quos_logInt64ToString(qint64_t num);


	/**
	 * Registers a log consumer callback (multi-slot, up to QUOS_LOG_CB_CNT).
	 * The callback is invoked with the log level, type string and the message body
	 * (without the timestamp/level prefix and trailing "\r\n").
	 * @param cb The callback function to register; NULL is invalid.
	 * @return OPRT_OK on success (idempotent when already registered);
	 *         OPRT_INVALID_PARM if cb is NULL; OPRT_COM_ERROR if all slots are occupied.
	 * @note The callback may be invoked while the internal log mutex is held: it must not call
	 *       any log API (e.g. Quos_logPrintf) and must not block or perform time-consuming operations.
	 * @note The callback function should not modify the log message string or its contents.
	 */
	oprt_ret Quos_logSetCb(Quos_logPrintfCb cb);

	/**
	 * Unregisters a registered log consumer callback (clears the matching slot).
	 * @param cb The callback function to unregister; NULL is invalid.
	 * @return OPRT_OK on success; OPRT_INVALID_PARM if cb is NULL;
	 *         OPRT_COM_ERROR if the callback is not registered.
	 */
	oprt_ret Quos_logUnsetCb(Quos_logPrintfCb cb);


	/**
	 * @brief Sets the log level for the Quos logging system.
	 *
	 * This function is used to set the global log level, which determines the types of log messages that will be shown.
	 * Log levels not within the specified range will result in an error return.
	 *
	 * @param level The log level to be set, must be within the range specified by the logging system.
	 * @return oprt_ret Returns the execution result: OPRT_OK for success, OPRT_LOG_INVALID_LEVEL for invalid log level.
	 */
	oprt_ret Quos_logSetUsrLevel(quint8_t level);

	/**
	 * @brief Get the current log level configuration.
	 *
	 * This function retrieves the current log level setting from the log configuration.
	 * The log level determines which severity of log messages will be displayed or recorded.
	 *
	 * @return quint8_t The current log level value.
	 */
	quint8_t Quos_logGetUsrLevel(void);


	#if (1 == CONFIG_KERNEL_ENABLE_TELEMETRY)
	/**
	 * @brief Enable or disable BLE log upload.
	 *
	 * @param enable TRUE to enable BLE upload, FALSE to disable.
	 * @return oprt_ret OPRT_OK on success.
	 */
	oprt_ret Quos_logSetBleEnable(qbool enable);

	/**
	 * @brief Set BLE upload minimum log level.
	 *
	 * Logs with level lower than this threshold are not uploaded by BLE.
	 *
	 * @param level Log level threshold.
	 * @return oprt_ret OPRT_OK on success, OPRT_LOG_INVALID_LEVEL on invalid level.
	 */
	oprt_ret Quos_logSetBleMinLevel(quint8_t level);

	/**
	 * @brief Get the current BLE upload minimum log level.
	 *
	 * @return quint8_t The current BLE log level threshold.
	 */
	quint8_t Quos_logGetBleMinLevel(void);

	/**
	 * @brief Set BLE upload channel.
	 *
	 * @param channelType BLE log channel type (QTH_BLE_LOG_TYPE_TXT or QTH_BLE_LOG_TYPE_RAW).
	 * @param conn_idx BLE connection index.
	 * @param att_idx BLE characteristic attribute index.
	 * @return oprt_ret OPRT_OK on success.
	 */
	oprt_ret Quos_logSetBleChannel(quint8_t channelType, quint8_t conn_idx, quint16_t att_idx);

	/**
	 * @brief Clear BLE upload channel.
	 *
	 * @param channelType BLE log channel type (QTH_BLE_LOG_TYPE_TXT or QTH_BLE_LOG_TYPE_RAW).
	 * @return oprt_ret OPRT_OK on success.
	 */
	oprt_ret Quos_logClearBleChannel(quint8_t channelType);

	/**
	 * @brief Set BLE upload type filter.
	 *
	 * If typeString is NULL or empty, all log types can be uploaded.
	 *
	 * @param typeString Type string used by Quos_logPrintf(TYPE,...), such as "APP_HEX".
	 * @return oprt_ret OPRT_OK on success.
	 */
	oprt_ret Quos_logSetBleTypeFilter(const char *typeString);
#endif


#if (1 == CONFIG_KERNEL_ENABLE_LOG_ASSERT)
#define QUOS_ASSERT(expr, format, ...)                                                    \
	do                                                                                    \
	{                                                                                     \
		if (!(expr))                                                                      \
		{                                                                                 \
			quos_logPrint(LL_FAIL, #TYPE, __FUNCTION__, __LINE__, format, ##__VA_ARGS__); \
			while (1)                                                                     \
				;                                                                         \
		}                                                                                 \
	} while (0);
#else
#define QUOS_ASSERT(expr, format, ...) \
	do                                 \
	{                                  \
	} while (0);
#endif
#ifdef __cplusplus
}
#endif

#endif /* __QUOS_LOG_H__ */
