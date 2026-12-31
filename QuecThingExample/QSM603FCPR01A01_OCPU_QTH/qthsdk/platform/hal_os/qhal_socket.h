/**
 * @file qhal_socket.h
 * @brief Socket HAL abstraction for TCP/UDP transport and DNS resolution.
 * @version 0.0.1
 * @date 2023.03.02
 * @details These APIs are used by HTTP, CoAP, OTA, DMP, MQTT, LAN control,
 *          and TLS transport helpers in this repo.
 * @note This header defines the common socket API contract.
 *       Concrete implementation details, timeout behavior, and supported
 *       protocol subset are platform-dependent.
 * @copyright Copyright 2022-2023 Quectel Inc. All Rights Reserved.
 */

#ifndef __QHAL_SOCKET_H__
#define __QHAL_SOCKET_H__

#include "qhal_types.h"
#include "qhal_os_define.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief Socket protocol type.
     */
    typedef enum
    {
        QHAL_PROTOCOL_TCP = 0, /**< TCP */
        QHAL_PROTOCOL_UDP = 1, /**< UDP */
        QHAL_PROTOCOL_RAW = 2  /**< RAW, if supported */
    } Qhal_socketProtocol_e;

    /**
     * @brief Create a socket.
     * @param[in] type Protocol type.
     * @return Non-negative socket fd on success, negative error code on failure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Create a socket that matches the requested protocol type.
     * - Return `QHAL_SOCKET_INVALID` or a negative error code when creation
     *   fails.
     * - Support `QHAL_PROTOCOL_RAW` only if the platform exposes it.
     *
     * @par Notes
     * - Upper layers create TCP sockets for MQTT, OTA, and cloud control paths
     *   and UDP sockets for LAN and discovery flows.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * Qhal_socket_t Qhal_socket_create(Qhal_socketProtocol_e type)
     * {
     *     qint32_t native_type;
     *
     *     if (type == QHAL_PROTOCOL_TCP)
     *     {
     *         native_type = CHIP_SOCK_STREAM;
     *     }
     *     else if (type == QHAL_PROTOCOL_UDP)
     *     {
     *         native_type = CHIP_SOCK_DGRAM;
     *     }
     *     else
     *     {
     *         return OPRT_SOCK_FD_INVALID;
     *     }
     *
     *     Qhal_socket_t fd = chip_socket_create(CHIP_AF_INET, native_type, 0);
     *     return (fd < 0) ? OPRT_SOCK_FD_INVALID : fd;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_socket_t fd = Qhal_socket_create(QHAL_PROTOCOL_TCP);
     * if (fd < 0)
     * {
     *     return fd;
     * }
     * @endcode
     */
    Qhal_socket_t Qhal_socket_create(Qhal_socketProtocol_e type);

    /**
     * @brief Set `SO_REUSEADDR`.
     * @param[in] fd Socket fd.
     * @param[in] optval 1 to enable, 0 to disable.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Enable or disable local address reuse before binding the socket.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if the platform does not expose
     *   the corresponding socket option.
     *
     * @par Notes
     * - This option is used by TCP server and UDP restart flows so the port can
     *   be rebound quickly after reconnects.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_setsockopt_reuseaddr(Qhal_socket_t fd, qint32_t optval)
     * {
     *     qint32_t enable = (optval != 0) ? 1 : 0;
     *
     *     if (chip_socket_setsockopt(fd, CHIP_SOL_SOCKET, CHIP_SO_REUSEADDR, &enable, sizeof(enable)) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_SETOPTION_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_setsockopt_reuseaddr(serverFd, 1) != OPRT_OK)
     * {
     *     Qhal_socket_close(serverFd);
     *     return OPRT_SOCK_SETOPTION_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_setsockopt_reuseaddr(Qhal_socket_t fd, qint32_t optval);

    /**
     * @brief Set send timeout (`SO_SNDTIMEO`).
     * @param[in] fd Socket fd.
     * @param[in] optval Timeout in milliseconds.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Convert the millisecond timeout to the platform's native send-timeout
     *   representation.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if send timeouts are unsupported.
     *
     * @par Notes
     * - This repo uses send timeouts in the transport wrapper before connect
     *   and during retry loops.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_setsockopt_sndtimeo(Qhal_socket_t fd, quint32_t optval)
     * {
     *     chip_socket_timeval_t timeout;
     *
     *     timeout.sec = optval / 1000;
     *     timeout.usec = (optval % 1000) * 1000;
     *     if (chip_socket_setsockopt(fd, CHIP_SOL_SOCKET, CHIP_SO_SNDTIMEO, &timeout, sizeof(timeout)) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_SETOPTION_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_setsockopt_sndtimeo(newFd, 10 * 1000) != OPRT_OK)
     * {
     *     Qhal_socket_close(newFd);
     *     return OPRT_SOCK_SETOPTION_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_setsockopt_sndtimeo(Qhal_socket_t fd, quint32_t optval);

    /**
     * @brief Set receive timeout (`SO_RCVTIMEO`).
     * @param[in] fd Socket fd.
     * @param[in] optval Timeout in milliseconds.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Convert the millisecond timeout to the platform's native receive-timeout
     *   representation.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if receive timeouts are unsupported.
     *
     * @par Notes
     * - HTTP, CoAP, and TLS wrappers in this repo rely on bounded receive waits
     *   so the main loop can continue making progress.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_setsockopt_rcvtimeo(Qhal_socket_t fd, quint32_t optval)
     * {
     *     chip_socket_timeval_t timeout;
     *
     *     timeout.sec = optval / 1000;
     *     timeout.usec = (optval % 1000) * 1000;
     *     if (chip_socket_setsockopt(fd, CHIP_SOL_SOCKET, CHIP_SO_RCVTIMEO, &timeout, sizeof(timeout)) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_SETOPTION_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_setsockopt_rcvtimeo(newFd, 10 * 1000) != OPRT_OK)
     * {
     *     Qhal_socket_close(newFd);
     *     return OPRT_SOCK_SETOPTION_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_setsockopt_rcvtimeo(Qhal_socket_t fd, quint32_t optval);

    /**
     * @brief Set `TCP_NODELAY`.
     * @param[in] fd Socket fd.
     * @param[in] optval 1 to enable, 0 to disable.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Enable or disable Nagle behavior on the socket.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if the platform does not expose
     *   TCP_NODELAY.
     *
     * @par Notes
     * - This option is typically enabled on latency-sensitive TCP client links.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_setsockopt_tcp_nodelay(Qhal_socket_t fd, qint32_t optval)
     * {
     *     qint32_t flag = (optval != 0) ? 1 : 0;
     *
     *     if (chip_socket_setsockopt(fd, CHIP_IPPROTO_TCP, CHIP_TCP_NODELAY, &flag, sizeof(flag)) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_SETOPTION_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_setsockopt_tcp_nodelay(newFd, 1) != OPRT_OK)
     * {
     *     Qhal_socket_close(newFd);
     *     return OPRT_SOCK_SETOPTION_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_setsockopt_tcp_nodelay(Qhal_socket_t fd, qint32_t optval);

    /**
     * @brief Get the local IPv4 address string for a specific network context.
     * @param[in] cid Context ID / PDP context ID, depending on platform.
     * @param[out] ipAddr Output buffer.
     * @param[in] ipAddrLen Output buffer length.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return the local IPv4 address associated with the specified context.
     * - Keep the output null-terminated and fit it within `ipAddrLen`.
     *
     * @par Notes
     * - In LTE builds, the context ID usually maps to the current PDP context.
     * - UDP and TCP client setup in this repo call this before binding.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_getLocalIp(quint8_t cid, char *ipAddr, quint32_t ipAddrLen)
     * {
     *     chip_net_contextInfo_t info;
     *
     *     if (ipAddr == NULL || ipAddrLen == 0)
     *     {
     *         return OPRT_INVALID_PARM;
     *     }
     *
     *     memset(&info, 0, sizeof(info));
     *     if (chip_net_get_context_info(cid, &info) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_GET_IP_FAILED;
     *     }
     *
     *     if (chip_net_ipv4_to_text(&info.local_ipv4, ipAddr, ipAddrLen) == NULL)
     *     {
     *         return OPRT_SOCK_GET_IP_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char localIpStr[QUOS_IP_ADDR_MAX_LEN];
     * if (Qhal_socket_getLocalIp(cid, localIpStr, sizeof(localIpStr)) != OPRT_OK)
     * {
     *     Qhal_socket_close(newFd);
     *     return OPRT_SOCK_GET_IP_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_getLocalIp(quint8_t cid, char *ipAddr, quint32_t ipAddrLen);

    /**
     * @brief Bind a local address and port.
     * @param[in] fd Socket fd.
     * @param[in] addr Local IPv4 string, or NULL for any address.
     * @param[in] port Local port.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Bind the socket to the requested local address and port.
     * - Treat `addr == NULL` as a wildcard bind when the platform supports it.
     *
     * @par Notes
     * - Server sockets in this repo bind with `NULL`, while client sockets bind
     *   to a context-specific local IP before connecting.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_bind(Qhal_socket_t fd, const char *addr, const quint16_t port)
     * {
     *     chip_sockaddr_in_t localAddr;
     *
     *     memset(&localAddr, 0, sizeof(localAddr));
     *     localAddr.family = CHIP_AF_INET;
     *     localAddr.port = chip_socket_hton16(port);
     *     if (addr != NULL)
     *     {
     *         if (chip_net_ipv4_from_text(addr, &localAddr.addr) != CHIP_OK)
     *         {
     *             return OPRT_SOCK_BIND_FAILED;
     *         }
     *     }
     *     else
     *     {
     *         localAddr.addr = chip_net_ipv4_any();
     *     }
     *
     *     if (chip_socket_bind(fd, (chip_sockaddr_t *)&localAddr, sizeof(localAddr)) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_BIND_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_bind(newFd, localIpStr, 0) != OPRT_OK)
     * {
     *     Qhal_socket_close(newFd);
     *     return OPRT_SOCK_BIND_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_bind(Qhal_socket_t fd, const char *addr, const quint16_t port);

    /**
     * @brief Put a socket into listen state.
     * @param[in] fd Socket fd.
     * @param[in] backlog Pending connection queue length.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Transition the socket into a listening state with the given backlog.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if server sockets are not supported.
     *
     * @par Notes
     * - Only TCP server flows use this API in the repo.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_listen(Qhal_socket_t fd, const qint32_t backlog)
     * {
     *     if (chip_socket_listen(fd, backlog) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_LISTEN_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_listen(serverFd, maxClient) != OPRT_OK)
     * {
     *     Qhal_socket_close(serverFd);
     *     return OPRT_SOCK_LISTEN_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_listen(Qhal_socket_t fd, const qint32_t backlog);

    /**
     * @brief Accept one incoming TCP connection.
     * @param[in] fd Listen socket fd.
     * @param[out] addr Peer IP output buffer, can be NULL.
     * @param[out] port Peer port output pointer, can be NULL.
     * @return Accepted socket fd on success, negative error code on failure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Accept an incoming TCP connection and return the accepted socket fd.
     * - Populate `addr` and `port` when the caller provides output buffers.
     * - For `addr`, use a bounded copy helper and guarantee a trailing `\0`
     *   when the platform writes the peer IPv4 string.
     *
     * @par Notes
     * - `Quos_connectTcpAccept()` in the kernel layer uses the returned socket
     *   fd and switches it to non-blocking mode after accept.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_accept(Qhal_socket_t fd, char *addr, quint16_t *port)
     * {
     *     chip_sockaddr_in_t peerAddr;
     *     chip_socklen_t peerLen = sizeof(peerAddr);
     *     Qhal_socket_t new_fd;
     *
     *     memset(&peerAddr, 0, sizeof(peerAddr));
     *     new_fd = chip_socket_accept(fd, (chip_sockaddr_t *)&peerAddr, &peerLen);
     *     if (new_fd < 0)
     *     {
     *         return OPRT_SOCK_ACCEPT_FAILED;
     *     }
     *
     *     if (addr != NULL)
     *     {
     *         const char *peer_ip = chip_net_ipv4_ntoa(&peerAddr.addr);
     *         if (peer_ip != NULL)
     *         {
     *             /// Use a bounded copy helper with the destination size.
     *             // Example: HAL_SNPRINTF(addr, addr_buf_len, "%s", peer_ip);
     *             // Or use a safe copy wrapper that always appends '\0'.
     *         }
     *     }
     *     if (port != NULL)
     *     {
     *         *port = chip_socket_ntoh16(peerAddr.port);
     *     }
     *
     *     return new_fd;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_socket_t clientFd = Qhal_socket_accept(serverFd, peerIp, &peerPort);
     * if (clientFd < 0)
     * {
     *     return clientFd;
     * }
     * if (Qhal_socket_setBlock(clientFd, FALSE) != OPRT_OK)
     * {
     *     Qhal_socket_close(clientFd);
     *     return OPRT_SOCK_SETOPTION_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_accept(Qhal_socket_t fd, char *addr, quint16_t *port);

    /**
     * @brief Connect a socket to a remote host.
     * @param[in] fd Socket fd.
     * @param[in] addr Remote IPv4 string or host string.
     * @param[in] port Remote port.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Connect the socket to the specified remote host or numeric address.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if outbound connections are not
     *   supported.
     *
     * @par Notes
     * - Upper layers typically apply send/receive timeouts and then switch the
     *   socket to non-blocking mode after connect.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_connect(Qhal_socket_t fd, const char *addr, const quint16_t port)
     * {
     *     chip_sockaddr_in_t remoteAddr;
     *
     *     memset(&remoteAddr, 0, sizeof(remoteAddr));
     *     remoteAddr.family = CHIP_AF_INET;
     *     remoteAddr.port = chip_socket_hton16(port);
     *     if (addr != NULL)
     *     {
     *         if (chip_net_ipv4_from_text(addr, &remoteAddr.addr) != CHIP_OK)
     *         {
     *             return OPRT_SOCK_CONNECT_FAILED;
     *         }
     *     }
     *     else
     *     {
     *         remoteAddr.addr = chip_net_ipv4_any();
     *     }
     *
     *     if (chip_socket_connect(fd, (chip_sockaddr_t *)&remoteAddr, sizeof(remoteAddr)) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_CONNECT_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_connect(newFd, remoteIp, remotePort) != OPRT_OK)
     * {
     *     Qhal_socket_close(newFd);
     *     return OPRT_SOCK_CONNECT_FAILED;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_connect(Qhal_socket_t fd, const char *addr, const quint16_t port);

    /**
     * @brief Set blocking or non-blocking mode.
     * @param[in] fd Socket fd.
     * @param[in] block TRUE for blocking, FALSE for non-blocking.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Switch the socket between blocking and non-blocking modes.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if the platform does not expose
     *   non-blocking control.
     *
     * @par Notes
     * - Kernel socket wrappers in this repo usually switch accepted or
     *   connected sockets to non-blocking mode after setup.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_setBlock(Qhal_socket_t fd, const qbool block)
     * {
     *     qint32_t flags = chip_socket_get_flags(fd);
     *
     *     if (flags < 0)
     *     {
     *         return OPRT_SOCK_SETOPTION_FAILED;
     *     }
     *
     *     if (block)
     *     {
     *         flags &= ~CHIP_SOCK_NONBLOCK;
     *     }
     *     else
     *     {
     *         flags |= CHIP_SOCK_NONBLOCK;
     *     }
     *
     *     if (chip_socket_set_flags(fd, flags) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_SETOPTION_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * oprt_ret ret = Qhal_socket_setBlock(newFd, FALSE);
     * if (ret != OPRT_OK)
     * {
     *     Qhal_socket_close(newFd);
     *     return ret;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_setBlock(Qhal_socket_t fd, const qbool block);

    /**
     * @brief Receive one UDP packet.
     * @param[in] fd Socket fd.
     * @param[out] buf Receive buffer.
     * @param[in] nbytes Buffer size.
     * @param[out] addr Sender IPv4 output buffer, can be NULL.
     * @param[out] port Sender port output pointer, can be NULL.
     * @return Non-negative bytes received on success, negative error code on failure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Receive up to `nbytes` bytes into `buf`.
     * - Optionally return the sender address and port on success.
     * - For `addr`, use a bounded copy helper and guarantee a trailing `\0`
     *   when the platform writes the sender IPv4 string.
     *
     * @par Notes
     * - The return value is the received byte count on success.
     * - `addr` and `port` are only populated when the receive succeeds.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_recvfrom(Qhal_socket_t fd, void *buf, const quint32_t nbytes, char *addr, quint16_t *port)
     * {
     *     chip_sockaddr_in_t peerAddr;
     *     chip_socklen_t peerLen = sizeof(peerAddr);
     *     qint32_t ret;
     *
     *     memset(&peerAddr, 0, sizeof(peerAddr));
     *     ret = chip_socket_recvfrom(fd, buf, nbytes, 0, (chip_sockaddr_t *)&peerAddr, &peerLen);
     *     if (ret < 0)
     *     {
     *         return OPRT_SOCK_RECV_FAILED;
     *     }
     *
     *     if (addr != NULL)
     *     {
     *         const char *peer_ip = chip_net_ipv4_ntoa(&peerAddr.addr);
     *         if (peer_ip != NULL)
     *         {
     *             // Use a bounded copy helper with the destination size.
     *             // Example: HAL_SNPRINTF(addr, addr_buf_len, "%s", peer_ip);
     *             // Or use a safe copy wrapper that always appends '\0'.
     *         }
     *     }
     *     if (port != NULL)
     *     {
     *         *port = chip_socket_ntoh16(peerAddr.port);
     *     }
     *
     *     return ret;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * qint32_t rxLen = Qhal_socket_recvfrom(fd, buf, sizeof(buf), peerIp, &peerPort);
     * if (rxLen > 0)
     * {
     *     app_udp_on_packet(peerIp, peerPort, buf, rxLen);
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_recvfrom(Qhal_socket_t fd, void *buf, const quint32_t nbytes, char *addr, quint16_t *port);

    /**
     * @brief Receive data from a connected socket.
     * @param[in] fd Socket fd.
     * @param[out] buf Receive buffer.
     * @param[in] nbytes Buffer size.
     * @return Non-negative bytes received on success, negative error code on failure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Receive up to `nbytes` bytes from the connected socket into `buf`.
     * - Return the byte count on success and a negative error code on failure.
     *
     * @par Notes
     * - TLS wrappers in this repo rely on the same connected-socket receive
     *   path after handshake completes.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_recv(Qhal_socket_t fd, void *buf, const quint32_t nbytes)
     * {
     *     qint32_t ret = chip_socket_recv(fd, buf, nbytes, 0);
     *     if (ret < 0)
     *     {
     *         return OPRT_SOCK_RECV_FAILED;
     *     }
     *
     *     return ret;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * qint32_t rxLen = Qhal_socket_recv(fd, buf, sizeof(buf));
     * if (rxLen == 0)
     * {
     *     return OPRT_SOCK_DISCONNECTED;
     * }
     * if (rxLen > 0)
     * {
     *     app_tcp_on_data(fd, buf, rxLen);
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_recv(Qhal_socket_t fd, void *buf, const quint32_t nbytes);

    /**
     * @brief Send one UDP packet.
     * @param[in] fd Socket fd.
     * @param[in] buf Data buffer.
     * @param[in] nbytes Data length.
     * @param[in] addr Target IPv4 string.
     * @param[in] port Target port.
     * @return Non-negative bytes sent on success, negative error code on failure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Send up to `nbytes` bytes to the requested remote address and port.
     * - Return the byte count on success and a negative error code on failure.
     *
     * @par Notes
     * - This API is used by UDP flows that already know the remote endpoint.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_send_to(Qhal_socket_t fd, const void *buf, const quint32_t nbytes, const char *addr, const quint16_t port)
     * {
     *     chip_sockaddr_in_t peerAddr;
     *     qint32_t ret;
     *
     *     memset(&peerAddr, 0, sizeof(peerAddr));
     *     peerAddr.family = CHIP_AF_INET;
     *     peerAddr.port = chip_socket_hton16(port);
     *     if (addr != NULL)
     *     {
     *         if (chip_net_ipv4_from_text(addr, &peerAddr.addr) != CHIP_OK)
     *         {
     *             return OPRT_SOCK_SEND_FAILED;
     *         }
     *     }
     *     else
     *     {
     *         peerAddr.addr = chip_net_ipv4_any();
     *     }
     *
     *     ret = chip_socket_sendto(fd, buf, nbytes, 0, (chip_sockaddr_t *)&peerAddr, sizeof(peerAddr));
     *     if (ret < 0)
     *     {
     *         return OPRT_SOCK_SEND_FAILED;
     *     }
     *
     *     return ret;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * quint32_t sentLen = 0;
     * while (sentLen < payloadLen)
     * {
     *     Qhal_fdSet_t writeSet;
     *     Qhal_socket_fd_zero(&writeSet);
     *     Qhal_socket_fd_set(fd, &writeSet);
     *     if (Qhal_socket_select(fd + 1, NULL, &writeSet, NULL, 500) <= 0)
     *     {
     *         return OPRT_SOCK_SEND_FAILED;
     *     }
     *     qint32_t ret = Qhal_socket_send_to(fd,
     *                                        (const quint8_t *)payload + sentLen,
     *                                        payloadLen - sentLen,
     *                                        peerIp,
     *                                        peerPort);
     *     if (ret <= 0)
     *     {
     *         return OPRT_SOCK_SEND_FAILED;
     *     }
     *     sentLen += (quint32_t)ret;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_send_to(Qhal_socket_t fd, const void *buf, const quint32_t nbytes, const char *addr, const quint16_t port);

    /**
     * @brief Send data on a connected socket.
     * @param[in] fd Socket fd.
     * @param[in] buf Data buffer.
     * @param[in] nbytes Data length.
     * @return Non-negative bytes sent on success, negative error code on failure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Send up to `nbytes` bytes on the connected socket.
     * - Return the byte count on success and a negative error code on failure.
     *
     * @par Notes
     * - TCP, TLS, and other connected transports in this repo use this path
     *   after connection setup completes.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_send(Qhal_socket_t fd, const void *buf, const quint32_t nbytes)
     * {
     *     qint32_t ret = chip_socket_send(fd, buf, nbytes, 0);
     *     if (ret < 0)
     *     {
     *         return OPRT_SOCK_SEND_FAILED;
     *     }
     *
     *     return ret;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * quint32_t sentLen = 0;
     * while (sentLen < payloadLen)
     * {
     *     Qhal_fdSet_t writeSet;
     *     Qhal_socket_fd_zero(&writeSet);
     *     Qhal_socket_fd_set(fd, &writeSet);
     *     if (Qhal_socket_select(fd + 1, NULL, &writeSet, NULL, 500) <= 0)
     *     {
     *         return OPRT_SOCK_SEND_FAILED;
     *     }
     *     qint32_t ret = Qhal_socket_send(fd,
     *                                     (const quint8_t *)payload + sentLen,
     *                                     payloadLen - sentLen);
     *     if (ret <= 0)
     *     {
     *         return OPRT_SOCK_SEND_FAILED;
     *     }
     *     sentLen += (quint32_t)ret;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_send(Qhal_socket_t fd, const void *buf, const quint32_t nbytes);

    /**
     * @brief Shutdown socket directions.
     * @param[in] fd Socket fd.
     * @param[in] how 0 read, 1 write, 2 both.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Shut down the requested socket direction(s).
     * - Return `OPRT_NOT_SUPPORTED` explicitly if the platform does not expose
     *   shutdown.
     *
     * @par Notes
     * - `how` uses the conventional read, write, and both-direction semantics.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_shutdown(Qhal_socket_t fd, const qint32_t how)
     * {
     *     if (chip_socket_shutdown(fd, how) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_SHUTDOWN_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * (void)Qhal_socket_shutdown(fd, 2);
     * @endcode
     */
    oprt_ret Qhal_socket_shutdown(Qhal_socket_t fd, const qint32_t how);

    /**
     * @brief Close a socket fd.
     * @param[in] fd Socket fd.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Close the socket and release the underlying OS resource.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if socket close is unavailable.
     *
     * @par Notes
     * - Upper layers always close sockets after a failed connect, a completed
     *   transfer, or when a timeout occurs.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_close(Qhal_socket_t fd)
     * {
     *     if (chip_socket_close(fd) != CHIP_OK)
     *     {
     *         return OPRT_SOCK_CLOSE_FAILED;
     *     }
     *
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (fd >= 0)
     * {
     *     (void)Qhal_socket_close(fd);
     *     fd = -1;
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_close(Qhal_socket_t fd);

    /**
     * @brief Get the last socket error code.
     * @return Platform socket error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return the most recent socket error when the platform exposes one.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if the platform does not provide
     *   a socket errno equivalent.
     *
     * @par Notes
     * - This repo does not rely on this API in the normal transport path, but
     *   it is useful for debug logging when supported.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_getErrno(void)
     * {
     *     return chip_socket_get_last_error();
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * oprt_ret ret = Qhal_socket_connect(fd, remoteIp, remotePort);
     * if (ret != OPRT_OK)
     * {
     *     app_transport_log("connect failed, hal=%d, sock=%d", ret, Qhal_socket_getErrno());
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_getErrno(void);

    /**
     * @brief Resolve a domain name to an IP list.
     * @param[in] cid Context ID / PDP context ID, depending on platform.
     * @param[in] domain Domain string.
     * @param[out] ip Array of IP string buffers.
     * @param[in] ipNumMax Maximum output IP count.
     * @return Non-negative resolved IP count on success, negative error code on failure.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Resolve the domain to one or more IPv4 strings within the requested
     *   context.
     * - Return the resolved IPv4 count on success.
     * - Return `0` when resolution fails or no IPv4 result is available.
     *
     * @par Notes
     * - This repo checks `<= 0` as a resolution failure before continuing with
     *   the connection path.
     * - The context ID is used for LTE PDP-aware DNS resolution.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_gethostbyname(quint8_t cid, const char *domain, char *ip[], quint32_t ipNumMax)
     * {
     *     chip_addrinfo_t *result = NULL;
     *     chip_addrinfo_t *node = NULL;
     *     quint32_t count = 0;
     *
     *     if (chip_dns_getaddrinfo(cid, domain, &result) != CHIP_OK || result == NULL)
     *     {
     *         return 0;
     *     }
     *
     *     for (node = result; node != NULL && count < ipNumMax; node = node->next)
     *     {
     *         if (node->family != CHIP_AF_INET)
     *         {
     *             continue;
     *         }
     *
     *         if (chip_net_ipv4_to_text(&node->addr.ipv4, ip[count], CHIP_IP_ADDR_TEXT_LEN) == NULL)
     *         {
     *             continue;
     *         }
     *         count++;
     *     }
     *
     *     chip_dns_freeaddrinfo(result);
     *     return (oprt_ret)count;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * char ipBuf[3][QUOS_IP_ADDR_MAX_LEN + 1];
     * char *ipList[3] = {ipBuf[0], ipBuf[1], ipBuf[2]};
     * qint32_t ipNum = Qhal_socket_gethostbyname(cid, domain, ipList, 3);
     * if (ipNum <= 0)
     * {
     *     return NULL;
     * }
     * return ipList[0];
     * @endcode
     */
    oprt_ret Qhal_socket_gethostbyname(quint8_t cid, const char *domain, char *ip[], quint32_t ipNumMax);

    /**
     * @brief Add an fd to an fd-set.
     * @param[in] fd Socket fd.
     * @param[in,out] fds FD set pointer.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Mark the specified fd in the fd-set.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if fd-set helpers are omitted.
     *
     * @par Notes
     * - These helpers wrap the platform fd-set representation used by
     *   `Qhal_socket_select()`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_fd_set(Qhal_socket_t fd, Qhal_fdSet_t *fds)
     * {
     *     chip_fd_set(fd, (chip_fd_set_t *)fds);
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_socket_fd_zero(&write_set);
     * (void)Qhal_socket_fd_set(sockFd, &write_set);
     * (void)Qhal_socket_select(sockFd + 1, NULL, &write_set, NULL, 500);
     * @endcode
     */
    oprt_ret Qhal_socket_fd_set(Qhal_socket_t fd, Qhal_fdSet_t *fds);

    /**
     * @brief Remove an fd from an fd-set.
     * @param[in] fd Socket fd.
     * @param[in,out] fds FD set pointer.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Clear the specified fd from the fd-set.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if fd-set helpers are omitted.
     *
     * @par Notes
     * - These helpers are used when transport code rebuilds the writable or
     *   readable set before calling `Qhal_socket_select()`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_fd_clear(Qhal_socket_t fd, Qhal_fdSet_t *fds)
     * {
     *     chip_fd_clear(fd, (chip_fd_set_t *)fds);
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (flush_finished)
     * {
     *     (void)Qhal_socket_fd_clear(sockFd, &write_set);
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_fd_clear(Qhal_socket_t fd, Qhal_fdSet_t *fds);

    /**
     * @brief Check whether fd is present in an fd-set.
     * @param[in] fd Socket fd.
     * @param[in] fds FD set pointer.
     * @return Non-zero if set, 0 if not set.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Return non-zero when the fd is present and 0 otherwise.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if fd-set helpers are omitted.
     *
     * @par Notes
     * - This is commonly checked after `Qhal_socket_select()` to see which
     *   socket became ready.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_fd_isset(Qhal_socket_t fd, Qhal_fdSet_t *fds)
     * {
     *     return chip_fd_isset(fd, (chip_fd_set_t *)fds);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * if (Qhal_socket_fd_isset(sockFd, &write_set))
     * {
     *     app_transport_try_flush(sockFd);
     * }
     * @endcode
     */
    oprt_ret Qhal_socket_fd_isset(Qhal_socket_t fd, Qhal_fdSet_t *fds);

    /**
     * @brief Clear all fds in an fd-set.
     * @param[in,out] fds FD set pointer.
     * @return OPRT_OK on success, otherwise error code.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Clear all members from the fd-set.
     * - Return `OPRT_NOT_SUPPORTED` explicitly if fd-set helpers are omitted.
     *
     * @par Notes
     * - Call this before populating a read or write set for a new select cycle.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * oprt_ret Qhal_socket_fd_zero(Qhal_fdSet_t *fds)
     * {
     *     chip_fd_zero((chip_fd_set_t *)fds);
     *     return OPRT_OK;
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_fdSet_t write_set;
     * (void)Qhal_socket_fd_zero(&write_set);
     * @endcode
     */
    oprt_ret Qhal_socket_fd_zero(Qhal_fdSet_t *fds);

    /**
     * @brief Wait for fd readiness.
     * @param[in] maxfd Maximum fd value plus one.
     * @param[in,out] readfds Read set, can be NULL.
     * @param[in,out] writefds Write set, can be NULL.
     * @param[in,out] errorfds Error set, can be NULL.
     * @param[in] ms_timeout Timeout in milliseconds.
     * @return Non-negative ready fd count on success, negative error code on failure.
     * @note In current platform adaptations, `ms_timeout == 0` means wait indefinitely.
     * @note LTE_AT(required)
     * @note LTE_Open(required)
     * @note WIFI_HEX(required)
     * @note WIFI_Open(required)
     * @note BLE_HEX(optional)
     * @note BLE_Open(optional)
     *
     * @par Requirements
     * - Wait for readiness on the requested fd sets and return the ready count.
     * - Treat `ms_timeout == 0` as an indefinite wait when the platform maps it
     *   that way, matching the current implementation in this repo.
     *
     * @par Notes
     * - The kernel connector uses this API to wait for write readiness before
     *   pushing buffered data.
     * - `readfds`, `writefds`, and `errorfds` may be `NULL`.
     *
     * @par Platform Adaptation Example
     * @code{.c}
     * qint32_t Qhal_socket_select(Qhal_socket_t maxfd, Qhal_fdSet_t *readfds, Qhal_fdSet_t *writefds, Qhal_fdSet_t *errorfds, quint32_t ms_timeout)
     * {
     *     chip_socket_timeval_t timeout;
     *     chip_socket_timeval_t *timeout_ptr = NULL;
     *
     *     if (ms_timeout != 0)
     *     {
     *         timeout.sec = ms_timeout / 1000;
     *         timeout.usec = (ms_timeout % 1000) * 1000;
     *         timeout_ptr = &timeout;
     *     }
     *
     *     return chip_socket_select(maxfd,
     *                               (chip_fd_set_t *)readfds,
     *                               (chip_fd_set_t *)writefds,
     *                               (chip_fd_set_t *)errorfds,
     *                               timeout_ptr);
     * }
     * @endcode
     *
     * @par Usage Example
     * @code{.c}
     * Qhal_socket_fd_zero(&write_set);
     * Qhal_socket_fd_set(sockFd, &write_set);
     * if (Qhal_socket_select(sockFd + 1, NULL, &write_set, NULL, 500) > 0 &&
     *     Qhal_socket_fd_isset(sockFd, &write_set))
     * {
     *     app_transport_try_flush(sockFd);
     * }
     * @endcode
     */
    qint32_t Qhal_socket_select(Qhal_socket_t maxfd, Qhal_fdSet_t *readfds, Qhal_fdSet_t *writefds, Qhal_fdSet_t *errorfds, quint32_t ms_timeout);

#ifdef __cplusplus
}
#endif

#endif /* __QHAL_SOCKET_H__ */
