#ifndef __QUOS_HTTP_H__
#define __QUOS_HTTP_H__

#include "quos_connect.h"
#include "quos_errorCode.h"

#ifdef __cplusplus
extern "C"
{
#endif

// 文件上传类型定义
typedef enum
{
    QUOS_HTTP_UPLOAD_TYPE_NONE = 0,         // 无文件上传
    QUOS_HTTP_UPLOAD_TYPE_PLAIN,            // 普通文件上传（直接作为请求体）
    QUOS_HTTP_UPLOAD_TYPE_MULTIPART         // multipart/form-data 上传
} Quos_httpUploadType_e;

/**
 * @brief HTTP请求数据结构体
 */
typedef struct
{
    char *rawHeaders;       // 自定义HTTP头部（不包含Content-Type和Content-Length）
    char *payload;          // 请求体数据
    quint32_t payloadLen;   // 请求体数据长度
} Quos_httpReqData_t;

typedef qbool (*Quos_httpFileWriteCb_f)(const char *filename, quint32_t offset, const void *buf, quint32_t len);
typedef qbool (*Quos_httpFileReadCb_f)(const char *filename, quint32_t offset, void *buf, quint32_t len);
typedef qbool (*Quos_httpEventCb_f)(void *httpFd, oprt_ret errCode, const char *retHeader, const void *value, quint32_t valLen);
typedef void (*Quos_httpProgressCb_f)(void *httpFd, quint32_t totalBytes, quint32_t currentBytes, quint32_t currentChunkSize);

// HTTP操作类型枚举
/**
 * @brief HTTP操作类型枚举
 */
typedef enum
{
    QUOS_HTTP_OP_NORMAL = 0,        // 普通HTTP请求
    QUOS_HTTP_OP_DOWNLOAD,          // 文件下载
    QUOS_HTTP_OP_UPLOAD,            // 文件上传
    QUOS_HTTP_OP_FORM_UPLOAD        // 表单文件上传
} Quos_httpOpType_e;

/**
 * @brief HTTP文件操作参数结构体
 * 
 * 该结构体使用联合体优化内存使用，根据操作类型选择相应的参数。
 * 进度回调函数用于通知文件下载或上传的进度，替代了原有的Quos_httpFileRate函数。
 */
typedef struct
{
    Quos_httpOpType_e opType;               // 操作类型
    Quos_httpFileWriteCb_f writeCb;         // 文件写入回调（用于下载）
    Quos_httpFileReadCb_f readCb;           // 文件读取回调（用于上传）
    Quos_httpProgressCb_f progressCb;       // 进度回调，用于通知下载或上传进度
    
    union {
        // 文件下载参数
        struct {
            char *filename;                 // 下载文件名
            quint32_t offset;               // 下载偏移量（断点续传）
        } download;
        
        // 文件上传参数
        struct {
            char *filename;                 // 上传文件名
            quint32_t size;                 // 文件大小
        } upload;
        
        // 表单文件上传参数
        struct {
            char *filename;                 // 上传文件名
            quint32_t size;                 // 文件大小
        } formUpload;
    } params;
} Quos_httpReqFile_t;

/**
 * @brief HTTP请求接口
 * @param[out] httpFd HTTP句柄
 * @param[in] cid 连接ID
 * @param[in] method HTTP方法 (GET/POST/PUT/DELETE等)
 * @param[in] urlA URL解析结构体
 * @param[in] ip 服务器IP地址
 * @param[in] sslKey SSL密钥，用于HTTPS连接，HTTP连接时可为NULL
 * @param[in] eventCB 事件回调函数
 * @param[in] reqData 请求数据，包含头部和载荷
 * @param[in] reqFile 文件操作参数，支持下载、上传和表单文件上传
 * @return 成功返回TRUE，失败返回FALSE
 * 
 * @note 该接口支持以下操作类型：
 *       - 普通HTTP请求：reqFile为NULL
 *       - 文件下载：reqFile->opType = QUOS_HTTP_OP_DOWNLOAD
 *       - 文件上传：reqFile->opType = QUOS_HTTP_OP_UPLOAD
 *       - 表单文件上传：reqFile->opType = QUOS_HTTP_OP_FORM_UPLOAD
 * 
 * @note 进度回调说明：
 *       - 通过reqFile->progressCb设置进度回调函数
 *       - 回调参数：httpFd(句柄), totalBytes(总字节数), currentBytes(当前字节数), currentChunkSize(当前块大小)
 *       - 下载时：totalBytes为文件总大小（如果服务器提供Content-Length），currentBytes为已下载字节数
 *       - 上传时：totalBytes为文件总大小，currentBytes为已上传字节数
 *       - chunked传输或无Content-Length时，totalBytes可能为0
 * 
 * @example 普通HTTP GET请求
 * @code
 * // HTTP请求 (sslKey为NULL)
 * Quos_httpGet(&httpFd, cid, urlA, ip, NULL, eventCB, NULL);
 * // 或者直接调用
 * Quos_httpRequest(&httpFd, cid, "GET", urlA, ip, NULL, eventCB, NULL, NULL);
 * @endcode
 * 
 * @example HTTPS POST请求
 * @code
 * Quos_httpReqData_t reqData = {
 *     .rawHeaders = "Content-Type: application/json\r\n",
 *     .payload = "{\"key\":\"value\"}",
 *     .payloadLen = strlen("{\"key\":\"value\"}")
 * };
 * // HTTPS请求 (sslKey非NULL)
 * Quos_httpPost(&httpFd, cid, urlA, ip, sslKey, eventCB, &reqData);
 * // 或者直接调用
 * Quos_httpRequest(&httpFd, cid, "POST", urlA, ip, sslKey, eventCB, &reqData, NULL);
 * @endcode
 * 
 * @example 文件下载（带进度回调）
 * @code
 * void progressCallback(void *httpFd, quint32_t totalBytes, quint32_t currentBytes, quint32_t currentChunkSize) {
 *     printf("下载进度: %u/%u bytes (%.1f%%)\n", currentBytes, totalBytes, 
 *            totalBytes > 0 ? (float)currentBytes * 100 / totalBytes : 0);
 * }
 * 
 * Quos_httpReqFile_t reqFile = {
 *     .opType = QUOS_HTTP_OP_DOWNLOAD,
 *     .params.download = {
 *         .filename = "download.bin",
 *         .offset = 0
 *     },
 *     .writeCb = fileWriteCallback,
 *     .progressCb = progressCallback
 * };
 * Quos_httpRequest(&httpFd, cid, "GET", urlA, ip, NULL, eventCB, NULL, &reqFile);
 * @endcode
 * 
 * @example 表单文件上传（带进度回调）
 * @code
 * void uploadProgressCallback(void *httpFd, quint32_t totalBytes, quint32_t currentBytes, quint32_t currentChunkSize) {
 *     printf("上传进度: %u/%u bytes (%.1f%%)\n", currentBytes, totalBytes, 
 *            totalBytes > 0 ? (float)currentBytes * 100 / totalBytes : 0);
 * }
 * 
 * Quos_httpReqFile_t reqFile = {
 *     .opType = QUOS_HTTP_OP_FORM_UPLOAD,
 *     .params.formUpload = {
 *         .filename = "upload.bin",
 *         .size = 1024
 *     },
 *     .readCb = fileReadCallback,
 *     .progressCb = uploadProgressCallback
 * };
 * Quos_httpRequest(&httpFd, cid, "POST", urlA, ip, NULL, eventCB, &reqData, &reqFile);
 * @endcode
 */
qbool Quos_httpRequest(void **httpFd, quint8_t cid, const char *method, Quos_urlAnalyze_t urlA, char *ip, Quos_connectSslKey_t *sslKey, Quos_httpEventCb_f eventCB, const Quos_httpReqData_t *reqData, const Quos_httpReqFile_t *reqFile);

// HTTP方法宏定义
#define Quos_httpGet(httpFd, cid, urlA, ip, sslKey, eventCB, reqData) \
    Quos_httpRequest(httpFd, cid, "GET", urlA, ip, sslKey, eventCB, reqData, NULL)

#define Quos_httpPost(httpFd, cid, urlA, ip, sslKey, eventCB, reqData) \
    Quos_httpRequest(httpFd, cid, "POST", urlA, ip, sslKey, eventCB, reqData, NULL)

#define Quos_httpPut(httpFd, cid, urlA, ip, sslKey, eventCB, reqData) \
    Quos_httpRequest(httpFd, cid, "PUT", urlA, ip, sslKey, eventCB, reqData, NULL)

#define Quos_httpDelete(httpFd, cid, urlA, ip, sslKey, eventCB, reqData) \
    Quos_httpRequest(httpFd, cid, "DELETE", urlA, ip, sslKey, eventCB, reqData, NULL)

#ifdef __cplusplus
}
#endif

#endif /* __QUOS_HTTP_H__ */