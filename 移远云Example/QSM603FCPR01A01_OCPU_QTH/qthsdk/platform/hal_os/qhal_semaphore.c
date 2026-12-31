#include "qhal_errorCode.h"
#include "qhal_semaphore.h"
#include "qhal_memory.h"
#include <semaphore.h>
#include <time.h>
#include <stdlib.h>
oprt_ret Qhal_semaphore_init(Qhal_sem_t *handle, const quint32_t sem_cnt, const quint32_t sem_max)
{
    UNUSED(sem_max);
    *handle = Qhal_mem_malloc(sizeof(sem_t));
    if(NULL == *handle)
    {
        return OPRT_MALLOC_FAILED;    
    }
    if (0 != sem_init(*handle, 0, sem_cnt))
    {
        return OPRT_SEM_CREAT_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_semaphore_wait(Qhal_sem_t handle, quint32_t timeout)
{
    if (NULL == handle)
    {
        return OPRT_INVALID_PARM;
    }

    int ret;
    if (timeout == QHAL_SEM_WAIT_FOREVER)
    {
        ret = sem_wait(handle);
    }
    else
    {
        if (0 == timeout)
        {
            timeout = 1;
        }
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_nsec += timeout % 1000 * 1000000;
        ts.tv_sec += timeout / 1000 + ts.tv_nsec / (1000000 * 1000);
        ts.tv_nsec %= 1000000 * 1000;
        ret = sem_timedwait(handle, &ts);
    }
    if (0 != ret)
    {
        return OPRT_SEM_WAIT_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_semaphore_post(Qhal_sem_t handle)
{
    if (NULL == handle)
    {
        return OPRT_INVALID_PARM;
    }
    if (0 != sem_post(handle))
    {
        return OPRT_SEM_POST_FAILED;
    }

    return OPRT_OK;
}

oprt_ret Qhal_semaphore_release(Qhal_sem_t handle)
{
    if (NULL == handle)
    {
        return OPRT_INVALID_PARM;
    }
    if (0 != sem_destroy(handle))
    {
        return OPRT_SEM_RELEASE_FAILED;
    }
    Qhal_mem_free(handle);
    return OPRT_OK;
}
