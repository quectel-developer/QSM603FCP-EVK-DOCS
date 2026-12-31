#include "qhal_system.h"
#include "qhal_log.h"
#include "qhal_errorCode.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <unistd.h>

oprt_ret Qhal_system_init(void)
{
    return OPRT_OK;
}
quint64_t Qhal_system_getMsMax(void)
{
    return 0x7fffffffffffffff;
}
quint64_t Qhal_system_getMs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (quint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

void Qhal_system_sleepMs(quint32_t ms)
{
    usleep(ms * 1000);
}

void Qhal_system_reset(void)
{
    Qhal_log_output("reboot now!\n");
    sleep(2);
    exit(0);
}

quint32_t Qhal_system_getRandom(void)
{
	static quint8_t cnt = 0;
    if (0 == cnt % 10)
    {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        srand(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
    }
    cnt++;
    return rand();
}

Qhal_resetReason_e Qhal_system_getResetReason()
{
    return QHAL_RESET_REASON_UNSUPPORT;
}

char *Qhal_system_getDevType(void)
{
    return "LINUX";
}

char *Qhal_system_getFwVersion(void)
{
    return ATI;
}

char *Qhal_system_getTestVersion(void)
{
    return V;
}

#include "qhal_cell.h"
#include "quos_ansic.h"
#include <ctype.h>
/* 读 sysfs 文本文件首行并去掉行尾换行 */
static qbool qhal_system_readLine(const char *path, char *buf, quint32_t len)
{
    FILE *fp;
    char *p;

    fp = fopen(path, "r");
    if (NULL == fp)
    {
        return FALSE;
    }
    if (NULL == fgets(buf, (int)len, fp))
    {
        fclose(fp);
        return FALSE;
    }
    fclose(fp);
    p = strpbrk(buf, "\r\n");
    if (NULL != p)
    {
        *p = '\0';
    }
    return ('\0' != buf[0]) ? TRUE : FALSE;
}

/* 提取字符串中的十六进制字符并转大写，返回字符数 */
static quint32_t qhal_system_hexExtract(const char *src, char *dst, quint32_t dstLen)
{
    quint32_t n = 0;
    const char *p;

    for (p = src; '\0' != *p; p++)
    {
        if (isxdigit((unsigned char)*p))
        {
            if (n + 1 < dstLen)
            {
                dst[n++] = (char)toupper((unsigned char)*p);
            }
        }
    }
    dst[n] = '\0';
    return n;
}

/* 设备唯一标识：优先 SoC UID（/proc/device-tree/serial-number，重启/换网卡不变），
 * 取不到时回退 IMEI/网卡枚举；输出 12 位十六进制，与 mac 字段容量对齐。
 * 不使用 SIOCGIFCONF 为主的方案：该接口只返回已配置 IPv4 的网卡，
 * SDK 启动早期网卡尚无地址时会取空 */
static char g_systemUuid[13] = {0};

char *Qhal_system_uuidGet(void)
{
    char line[128];
    char hex[32];
    quint32_t hexLen;

    if ('\0' != g_systemUuid[0])
    {
        return g_systemUuid;
    }

    if (qhal_system_readLine("/proc/device-tree/serial-number", line, sizeof(line)))
    {
        hexLen = qhal_system_hexExtract(line, hex, sizeof(hex));
        if (hexLen >= 12)
        {
            Quos_memmove(g_systemUuid, hex + hexLen - 12, 12);
            g_systemUuid[12] = '\0';
            return g_systemUuid;
        }
    }

    {
        char imei[QHAL_CELL_IMEI_LEN + 1] = {0};

        Qhal_cell_imeiGet(imei);
        Quos_memmove(g_systemUuid, imei, sizeof(g_systemUuid) - 1);
        g_systemUuid[sizeof(g_systemUuid) - 1] = '\0';
    }
    return g_systemUuid;
}