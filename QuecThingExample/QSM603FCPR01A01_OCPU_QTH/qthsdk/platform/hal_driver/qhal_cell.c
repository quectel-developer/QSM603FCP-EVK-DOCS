#include "qhal_cell.h"
#include "qhal_log.h"
#include "qhal_errorCode.h"

#include <string.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

oprt_ret Qhal_cell_connect(quint8_t pdpcid, char *apn, char *username, char *password, Qhal_cell_connectCb_f cb)
{
    UNUSED(pdpcid);
    UNUSED(apn);
    UNUSED(username);
    UNUSED(password);
    UNUSED(cb);
    return OPRT_OK;
}

oprt_ret Qhal_cell_disconnect(quint8_t pdpcid)
{
    UNUSED(pdpcid);
    return OPRT_OK;
}

oprt_ret Qhal_cell_statusGet(quint8_t pdpcid)
{
    UNUSED(pdpcid);
    return OPRT_OK;
}

oprt_ret Qhal_cell_apnGet(quint8_t pdpcid, char apn[QHAL_CELL_APN_LEN+1], char username[QHAL_CELL_APN_USERNAME_LEN+1], char password[QHAL_CELL_APN_PASSWORD_LEN+1])
{
    UNUSED(pdpcid);
    UNUSED(apn);
    UNUSED(username);
    UNUSED(password);
    return OPRT_OK;
}

/* 0: 只有主cell, 1-QHAL_CELL_MAX_NEIGHBOR_NUM: 邻居cell数量 */
oprt_ret Qhal_cell_get_nwinfo(Qhal_cellServing_t *sinfo, Qhal_cellNeighbor_t (*ninfo)[QHAL_CELL_MAX_NEIGHBOR_NUM], quint32_t ncount)
{
    UNUSED(sinfo);
    UNUSED(ninfo);
    UNUSED(ncount);

    quint32_t cnt = 0;
    sinfo->rat = QHAL_CELL_LTE;
    sinfo->mcc = 460;
    sinfo->mnc = 0;
    sinfo->lac = 9866;
    sinfo->cellid = 115287107;
    sinfo->rsrp = 0;
    sinfo->rsrq = 0;
    sinfo->snr = 0;
    sinfo->rssi = -91;
    
    if(ncount > 0)
    {
        (*ninfo)[0].rat = QHAL_CELL_LTE;
        (*ninfo)[0].mcc = 460;
        (*ninfo)[0].mnc = 0;
        (*ninfo)[0].lac = 9866;
        (*ninfo)[0].cellid = 115258433;
        (*ninfo)[0].rssi = -102;
        cnt ++;
    }
    
    if(ncount > 1)
    {
        (*ninfo)[1].rat = QHAL_CELL_LTE;
        (*ninfo)[1].mcc = 460;
        (*ninfo)[1].mnc = 0;
        (*ninfo)[1].lac = 9866;
        (*ninfo)[1].cellid = 115287106;
        (*ninfo)[1].rssi = -92;
        cnt ++;
    }
    
    if(ncount > 2)
    {
        (*ninfo)[2].rat = QHAL_CELL_LTE;
        (*ninfo)[2].mcc = 460;
        (*ninfo)[2].mnc = 0;
        (*ninfo)[2].lac = 9866;
        (*ninfo)[2].cellid = 215665537;
        (*ninfo)[2].rssi = -98;
        cnt ++;
    }
    return cnt;
}

Qhal_cellPdpcid_t Qhal_cell_pdpRangeGet(void)
{
    Qhal_cellPdpcid_t pdp = {0, 0};
    return pdp;
}

oprt_ret Qhal_cell_imeiGet(char imei[QHAL_CELL_IMEI_LEN + 1])
{
    struct ifreq ifr;
    struct ifconf ifc;
    char buf[1024];

    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (-1 == sock)
    {
        Qhal_log_output("socket error\n");
        return OPRT_CELL_IMEI_INVAILD;
    }

    ifc.ifc_len = sizeof(buf);
    ifc.ifc_buf = buf;
    if (-1 == ioctl(sock, SIOCGIFCONF, &ifc))
    {
        Qhal_log_output("ioctl error\n");
        close(sock);
        return OPRT_CELL_IMEI_INVAILD;
    }

    struct ifreq *it = ifc.ifc_req;
    const struct ifreq *const end = it + (ifc.ifc_len / sizeof(struct ifreq));
    int count = 0;
    for (; it != end; ++it)
    {
        strncpy(ifr.ifr_name, it->ifr_name, IFNAMSIZ);
        if (0 == ioctl(sock, SIOCGIFFLAGS, &ifr))
        {
            if (!(ifr.ifr_flags & IFF_LOOPBACK))
            {
                if (0 == ioctl(sock, SIOCGIFHWADDR, &ifr))
                {
                    count++;
                    unsigned char *ptr = (unsigned char *)&ifr.ifr_ifru.ifru_hwaddr.sa_data[0];
                    snprintf(imei, 64, "%02X%02X%02X%02X%02X%02X", ptr[0], ptr[1], ptr[2], ptr[3], ptr[4], ptr[5]);
                    Qhal_log_output("Interface name[%d]:%s , Mac address : %s\n", count, ifr.ifr_name, imei);
                    close(sock);
                    return OPRT_OK;
                }
            }
        }
        else
        {
            Qhal_log_output("get mac info error\n");
            close(sock);
            return OPRT_NOT_FOUND;
        }
    }
    close(sock);
    return OPRT_NOT_FOUND;
}