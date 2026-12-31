#include "qhal_flash.h"
#include "qhal_errorCode.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define FLASH_FILE_NAME "./flash.bin"
static FILE *flash_handle = NULL;

oprt_ret Qhal_flash_set_protect(const quint8_t enable)
{
    UNUSED(enable);
    return OPRT_NOT_SUPPORTED;
}

oprt_ret Qhal_flash_read(quint32_t addr, quint8_t *dst, quint32_t size)
{
    if(NULL == flash_handle)
    {
        flash_handle = fopen(FLASH_FILE_NAME, "rb+");
        if(NULL == flash_handle)
        {
            flash_handle = fopen(FLASH_FILE_NAME, "wb+");
            if(NULL == flash_handle)
            {
                return OPRT_FILE_OPEN_FAILED;
            }
        }
    }
    if ((quint32_t)ftell(flash_handle) != addr)
    {
        if(0 != fseek(flash_handle, addr, SEEK_SET))
        {
            return OPRT_FILE_READ_FAILED;
        }
    }
    if (0 >= fread(dst, 1, size, flash_handle))
    {
        return OPRT_FILE_READ_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_flash_write(quint32_t addr, quint8_t *src, quint32_t size)
{
    if(NULL == flash_handle)
    {
        flash_handle = fopen(FLASH_FILE_NAME, "rb+");
        if(NULL == flash_handle)
        {
            flash_handle = fopen(FLASH_FILE_NAME, "wb+");
            if(NULL == flash_handle)
            {
                return OPRT_FILE_OPEN_FAILED;
            }
        }
    }
    if ((quint32_t)ftell(flash_handle) != addr)
    {
        if(0 != fseek(flash_handle, addr, SEEK_SET))
        {
            return OPRT_FILE_READ_FAILED;
        }
    }
    if (size != fwrite(src, 1, size, flash_handle))
    {
        return OPRT_FILE_WRITE_FAILED;
    }
    fflush(flash_handle);
    return OPRT_OK;
}

oprt_ret Qhal_flash_erase(quint32_t addr, quint32_t size)
{
    UNUSED(addr);
    UNUSED(size);
    return OPRT_OK;
}

oprt_ret Qhal_flash_lock(quint32_t addr, quint32_t size)
{
    UNUSED(addr);
    UNUSED(size);
    return OPRT_NOT_SUPPORTED;    
}

oprt_ret Qhal_flash_unlock(quint32_t addr, quint32_t size)
{
    UNUSED(addr);
    UNUSED(size);
    return OPRT_NOT_SUPPORTED; 
}

oprt_ret Qhal_flash_getPartitionInfo(Qhal_flash_paritionType_e type, Qhal_flash_partitionInfo_t *info)
{
    oprt_ret ret = OPRT_NOT_SUPPORTED;

    if (QHAL_FLASH_PARTITION_TYPE_FOTA == type || QHAL_FLASH_PARTITION_TYPE_SOTA == type)
    {
        info->block_size = 1024*4;
        info->start_addr = 0;
        info->size = 1024*1024; // 1024K
        ret = OPRT_OK;
    }
    else if (QHAL_FLASH_PARTITION_TYPE_QTHSDK_CONFIG == type)
    {
        info->block_size = 1024*4;
        info->start_addr = 1024*1024; // append OTA partition
        info->size = 4*1024; // 4K
        ret = OPRT_OK;
    }
    else if (QHAL_FLASH_PARTITION_TYPE_QTHSDK_CONFIG_BAK == type)
    {
        info->block_size = 1024*4;
        info->start_addr = 1024*1024 + 4*1024; // append QTHSDK_CONFIG partition
        info->size = 4*1024; // 4K
        ret = OPRT_OK;
    }
    return ret;
}

