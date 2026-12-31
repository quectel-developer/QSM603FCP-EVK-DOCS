#include "qhal_memory.h"
#include <stdlib.h>

void *Qhal_mem_realloc(void *ptr, quint32_t size)
{
    return realloc(ptr, size);
}

void *Qhal_mem_malloc(quint32_t size)
{
    return malloc(size);
}

void Qhal_mem_free(void *ptr)
{
    free(ptr);
}

quint32_t Qhal_mem_getFreeHeapSize(void)
{
    return 1024 * 1024;
}