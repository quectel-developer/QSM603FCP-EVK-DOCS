#include "qhal_socket.h"
#include "qhal_errorCode.h"
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <stddef.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/tcp.h>

Qhal_socket_t Qhal_socket_create(Qhal_socketProtocol_e type)
{
    Qhal_socket_t fd = -1;

    if (QHAL_PROTOCOL_TCP == type)
    {
        fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    }
    else if (QHAL_PROTOCOL_UDP == type)
    {
        fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    }
    else if (QHAL_PROTOCOL_RAW == type)
    {
        fd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);
    }
    else
    {
        return OPRT_INVALID_PARM;
    }
    if (fd < 0)
    {
        return -errno;
    }
    return fd;
}

oprt_ret Qhal_socket_setsockopt_reuseaddr(Qhal_socket_t fd, qint32_t optval)
{
    int size = (int)optval;
    if (0 != setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &size, sizeof(size)))
    {
        return -errno;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_setsockopt_sndtimeo(Qhal_socket_t fd, quint32_t optval)
{
    struct timeval timeout;
    timeout.tv_sec = optval / 1000;
    timeout.tv_usec = optval % 1000;
    if (0 != setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)))
    {
        return -errno;
    }
    return OPRT_OK;
}
oprt_ret Qhal_socket_setsockopt_rcvtimeo(Qhal_socket_t fd, quint32_t optval)
{
    struct timeval timeout;
    timeout.tv_sec = optval / 1000;
    timeout.tv_usec = optval % 1000;
    if (0 != setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)))
    {
        return -errno;
    }
    return OPRT_OK;
}
oprt_ret Qhal_socket_setsockopt_tcp_nodelay(Qhal_socket_t fd, qint32_t optval)
{
    int flag = (int)optval;
    if (0 != setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag)))
    {
        return -errno;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_bind(Qhal_socket_t fd, const char *addr, const quint16_t port)
{
    struct sockaddr_in addr_in;
    bzero(&addr_in, sizeof(addr));
    addr_in.sin_family = AF_INET;
    addr_in.sin_port = htons(port);
    if (addr)
    {
        addr_in.sin_addr.s_addr = inet_addr(addr);
    }
    else
    {
        addr_in.sin_addr.s_addr = htonl(INADDR_ANY);
    }

    if (0 != bind(fd, (struct sockaddr *)&addr_in, sizeof(addr_in)))
    {
        return -errno;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_listen(Qhal_socket_t fd, const qint32_t backlog)
{
    if (0 != listen(fd, backlog))
    {
        return -errno;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_accept(Qhal_socket_t fd, char *addr, quint16_t *port)
{
    struct sockaddr_in sock_addr;
    socklen_t len = sizeof(struct sockaddr_in);
    if (0 != accept(fd, (struct sockaddr *)&sock_addr, &len))
    {
        return -errno;
    }
    if (addr)
    {
        char *addr_str = inet_ntoa(sock_addr.sin_addr);
        strcpy(addr, addr_str);
    }
    if (port)
    {
        *port = ntohs(sock_addr.sin_port);
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_connect(Qhal_socket_t fd, const char *addr, const quint16_t port)
{
    struct sockaddr_in addr_in;
    bzero(&addr_in, sizeof(addr));
    addr_in.sin_family = AF_INET;
    addr_in.sin_port = htons(port);
    if (addr)
    {
        addr_in.sin_addr.s_addr = inet_addr(addr);
    }
    else
    {
        addr_in.sin_addr.s_addr = htonl(INADDR_ANY);
    }

    qint32_t ret = connect(fd, (struct sockaddr *)&addr_in, sizeof(addr_in));

    if (ret < 0)
    {
        if (EINPROGRESS == errno)
        {
            return OPRT_SOCK_CONNECT_INPROGRESS;
        }
        return OPRT_SOCK_CONN_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_setBlock(Qhal_socket_t fd, const qbool block)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0)
    {
        return -errno;
    }
    if (block)
    {
        flags &= ~O_NONBLOCK;
    }
    else
    {
        flags |= O_NONBLOCK;
    }
    if (fcntl(fd, F_SETFL, flags) < 0)
    {
        return -errno;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_recvfrom(Qhal_socket_t fd, void *buf, const quint32_t nbytes, char *addr, quint16_t *port)
{
    struct sockaddr_in sock_addr;
    socklen_t len = sizeof(struct sockaddr_in);
    oprt_ret ret = (oprt_ret)recvfrom(fd, buf, nbytes, 0, (struct sockaddr *)&sock_addr, &len);
    if (0 > ret)
    {
        ret = -errno;
    }
    else if (0 < ret)
    {
        if (addr)
        {
            char *addr_str = inet_ntoa(sock_addr.sin_addr);
            strcpy(addr, addr_str);
        }
        if (port)
        {
            *port = ntohs((sock_addr.sin_port));
        }
    }

    return ret;
}

oprt_ret Qhal_socket_recv(Qhal_socket_t fd, void *buf, const quint32_t nbytes)
{
    oprt_ret ret = (oprt_ret)recv(fd, buf, nbytes, 0);
    if (0 > ret)
    {
        return -errno;
    }
    return ret;
}

oprt_ret Qhal_socket_send_to(Qhal_socket_t fd, const void *buf, const quint32_t nbytes, const char *addr, const quint16_t port)
{
    struct sockaddr_in addr_in;
    bzero(&addr_in, sizeof(addr));
    addr_in.sin_family = AF_INET;
    addr_in.sin_port = htons(port);
    if (addr)
    {
        addr_in.sin_addr.s_addr = inet_addr(addr);
    }
    else
    {
        addr_in.sin_addr.s_addr = htonl(INADDR_ANY);
    }
    oprt_ret ret = sendto(fd, buf, nbytes, 0, (struct sockaddr *)&addr_in, sizeof(addr_in));
    if (0 > ret)
    {
        return -errno;
    }
    return ret;
}

oprt_ret Qhal_socket_send(Qhal_socket_t fd, const void *buf, const quint32_t nbytes)
{
    oprt_ret ret = send(fd, buf, nbytes, 0);
    if (0 > ret)
    {
        return -errno;
    }
    return ret;
}

oprt_ret Qhal_socket_shutdown(Qhal_socket_t fd, const qint32_t how)
{
    if (0 != shutdown(fd, how))
    {
        return -errno;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_close(Qhal_socket_t fd)
{
    if (0 != close(fd))
    {
        return -errno;
    }
    return OPRT_OK;
}

oprt_ret Qhal_socket_getErrno(void)
{
    return errno;
}

oprt_ret Qhal_socket_gethostbyname(quint8_t cid, const char *domain, char *ip[], quint32_t ipNumMax)
{
    UNUSED(cid);
    struct hostent *host = NULL;
    if (NULL == (host = gethostbyname(domain)))
    {
        return -h_errno;
    }

    quint32_t i;
    for (i = 0; NULL != host->h_addr_list[i] && i < ipNumMax; i++)
    {
        strcpy(ip[i], inet_ntoa(*(struct in_addr *)host->h_addr_list[i]));
    }

    return (oprt_ret)i;
}

#define QL_TO_SYS_FD_SET(fds) ((fd_set *)fds)

oprt_ret Qhal_socket_fd_set(Qhal_socket_t fd, Qhal_fdSet_t *fds)
{
    FD_SET(fd, QL_TO_SYS_FD_SET(fds));

    return OPRT_OK;
}

oprt_ret Qhal_socket_fd_clear(Qhal_socket_t fd, Qhal_fdSet_t *fds)
{
    FD_CLR(fd, QL_TO_SYS_FD_SET(fds));

    return OPRT_OK;
}

oprt_ret Qhal_socket_fd_isset(Qhal_socket_t fd, Qhal_fdSet_t *fds)
{
    return FD_ISSET(fd, QL_TO_SYS_FD_SET(fds));
}

oprt_ret Qhal_socket_fd_zero(Qhal_fdSet_t *fds)
{
    FD_ZERO(QL_TO_SYS_FD_SET(fds));

    return OPRT_OK;
}

qint32_t Qhal_socket_select(Qhal_socket_t maxfd, Qhal_fdSet_t *readfds, Qhal_fdSet_t *writefds, Qhal_fdSet_t *errorfds, quint32_t ms_timeout)
{
    struct timeval *tmp = NULL;
    struct timeval timeout = {ms_timeout / 1000, (ms_timeout % 1000) * 1000};
    if (0 != ms_timeout)
    {
        tmp = &timeout;
    }
    else
    {
        tmp = NULL;
    }

    return select(maxfd, (fd_set *)readfds, (fd_set *)writefds, (fd_set *)errorfds, tmp);
}

oprt_ret Qhal_socket_getLocalIp(quint8_t cid, char *ipAddr, quint32_t ipAddrLen)
{
    UNUSED(cid);
    struct in_addr addr;
    addr.s_addr = htonl(INADDR_ANY);
    strncpy(ipAddr, inet_ntoa(addr), ipAddrLen);
    return OPRT_OK;
}