#include "qhal_ota.h"
#include "qhal_memory.h"
#include "qhal_system.h"
#include "qhal_errorCode.h"
#include "qhal_log.h"
#include "qhal_file.h"
#include <stdlib.h>

#define QTH_FOTA_FILE_NAME "fota.bin"
#define QTH_SOTA_FILE_NAME "sota.bin"

quint32_t Qhal_ota_getMaxSize(Qhal_otaType_e type)
{
    UNUSED(type);
    return 1024 * 1024 * 10 * 4 / 5;
}

oprt_ret Qhal_ota_start(Qhal_otaType_e type, quint8_t pdpcid, Qhal_ota_file_info_t info[], quint8_t count, char *sourceVer, char *targetVer)
{
    UNUSED(type);
    UNUSED(pdpcid);
    UNUSED(info);
    UNUSED(count);
    UNUSED(sourceVer);
    UNUSED(targetVer);
    
    if(QHAL_OTA_TYPE_MODULE == type)
    {
        #if 1  //QTHSDK负责文件下载和升级
        if(count > 1)
        {
            Qhal_log_output("FOTA not supporting multi firmware OTA.\r\n");
            return OPRT_NOT_SUPPORTED;
        }
        #else  //模组自行进行下载和升级
        quint8_t i = 0;
        char *cmdBuf = Qhal_mem_malloc(1024);
        for (i = 0; i < count; i++)
        {
            Qhal_log_output("size:%d, url:%s, md5:%s\r\n",info[i].size, info[i].url, info[i].md5);
            HAL_SNPRINTF(cmdBuf, 1024, "curl -r %d-%d \"%s\" -o fota%d.bin", 0, info[i].size, info[i].url, i);
            qint32_t ret = system(cmdBuf);
            Qhal_mem_free(cmdBuf);
            if(0 != ret)
            {
                Qhal_log_output("cmd exec fail[%d]:%s\r\n", ret, cmdBuf);
                return OPRT_OTA_DOWNLOAD_FAILED;
            }
        }
        Qhal_system_reset();
        #endif
    }
    else
    {
        if(count > 1)
        {
            Qhal_log_output("SOTA not supporting multi firmware OTA.\r\n");
            return OPRT_NOT_SUPPORTED;
        }
    }
    return OPRT_OK;
}

oprt_ret Qhal_ota_process(Qhal_otaType_e type, quint32_t offset, quint8_t *data, quint32_t len)
{
    UNUSED(type);
    UNUSED(offset);
    UNUSED(data);
    UNUSED(len);
    char *filename = NULL;
    if(QHAL_OTA_TYPE_MCU == type)
    {
        filename = QTH_SOTA_FILE_NAME;
    }
    else
    {
        filename = QTH_FOTA_FILE_NAME;
    }
    Qhal_file_t fd = Qhal_file_open(filename , (0 == offset) ? (QHAL_O_CREAT | QHAL_O_RDWR) : QHAL_O_RDWR);
    if(fd == QHAL_FILE_INVALID)
    {
        fd = Qhal_file_open(filename, QHAL_O_CREAT|QHAL_O_RDWR);
        if(fd == QHAL_FILE_INVALID)
        {
            Qhal_log_output("open fail, filename:%s", filename);
            return 0;
        }
    }
    if(OPRT_OK != Qhal_file_seek(fd, offset, QHAL_SEEK_SET) || (qint32_t)len != Qhal_file_write(fd, (void *)data, len))
    {
        Qhal_log_output("write fail, filename:%s", filename);
        Qhal_file_close(fd);
        return 0;
    }
    Qhal_file_close(fd);
    return OPRT_OK;
}

oprt_ret Qhal_ota_end(qbool result)
{
    UNUSED(result);
    Qhal_system_reset();
    return OPRT_OK;
}

oprt_ret Qhal_ota_getData(Qhal_otaType_e type, quint32_t offset, quint8_t *data, quint32_t len)
{
    UNUSED(type);
    UNUSED(offset);
    UNUSED(data);
    UNUSED(len);
    char *filename = NULL;
    if(QHAL_OTA_TYPE_MCU == type)
    {
        filename = QTH_SOTA_FILE_NAME;
    }
    else
    {
        filename = QTH_FOTA_FILE_NAME;
    }
    Qhal_file_t fd = Qhal_file_open(filename, QHAL_O_RDONLY);
    if(fd == QHAL_FILE_INVALID)
    {
        Qhal_log_output("open fail, filename:%s", filename);
        return 0;
    }
    if(OPRT_OK != Qhal_file_seek(fd, offset, QHAL_SEEK_SET) || (oprt_ret)len != Qhal_file_read(fd, data, len))
    {
        Qhal_file_close(fd);
        Qhal_log_output("read fail, filename:%s", filename);
        return 0;
    }
    Qhal_file_close(fd);
    return OPRT_OK;
}
