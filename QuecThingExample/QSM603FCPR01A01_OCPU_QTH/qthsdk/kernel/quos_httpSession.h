#ifndef __QUOS_HTTP_SESSION_H__
#define __QUOS_HTTP_SESSION_H__

#include "quos_http.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 打开 HTTP 长连接会话（一次建连，多次请求复用同一连接）
 * @param[out] sess 会话句柄（连接失效时由内核置 NULL）
 * @param[in] cid 连接ID
 * @param[in] urlA URL解析结构体（domain/port/isSecure 用于建连）
 * @param[in] ip 服务器IP地址
 * @param[in] sslKey SSL密钥，HTTPS 时非NULL，HTTP 时为NULL
 * @return 成功返回TRUE，失败返回FALSE
 *
 * @note 本组接口与 Quos_httpRequest 相互独立，既有一次性请求的行为完全不变。
 * @note 会话内请求串行；不支持文件上传/下载/multipart；不支持 1xx 中间响应。
 * @note 会话不会自动超时关闭，空闲时应由调用方调用 Quos_httpSessionClose 释放。
 * @note 对端断开时内核销毁会话并将调用方句柄置 NULL，下次使用前需重新 Open。
 */
qbool Quos_httpSessionOpen(void **sess, quint8_t cid, Quos_urlAnalyze_t urlA, char *ip, Quos_connectSslKey_t *sslKey);

/**
 * @brief 在会话上发起一次请求（复用已建立的连接）
 * @param[in] sess 会话句柄
 * @param[in] method HTTP方法 (GET/POST/PUT/DELETE等)
 * @param[in] urlA URL解析结构体（urlA.path 组装请求行，urlA.domain/port 组装 Host）
 * @param[in] eventCB 事件回调函数
 * @param[in] reqData 请求数据，包含头部和载荷（可为NULL）
 * @return 成功返回TRUE，失败返回FALSE（会话无效/上一请求未完成/参数非法）
 *
 * @note 请求不携带 Connection: close，响应完成后连接保留供下一次请求复用。
 * @note 回调参数 retHeader/value 仅在回调期间有效，回调返回后由内核释放；
 *       回调运行在 socket 任务上下文，可在回调内发起下一次请求，但不得阻塞或耗时。
 * @note 响应体以 Content-Length 或 chunked 结束标记界定；无界定且带 body 的响应
 *       视为协议异常并关闭会话。
 */
qbool Quos_httpSessionRequest(void *sess, const char *method, Quos_urlAnalyze_t urlA, Quos_httpEventCb_f eventCB, const Quos_httpReqData_t *reqData);

/**
 * @brief 关闭会话（关闭连接并释放资源）
 * @param[in] sess 会话句柄
 * @note 需传入 Quos_httpSessionOpen 时的同一变量；关闭后该变量被内核置 NULL，
 *       在途请求不再回调。
 */
void Quos_httpSessionClose(void *sess);

#ifdef __cplusplus
}
#endif

#endif /* __QUOS_HTTP_SESSION_H__ */
