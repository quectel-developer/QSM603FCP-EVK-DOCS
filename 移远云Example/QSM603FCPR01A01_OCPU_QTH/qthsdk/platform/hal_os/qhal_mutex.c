#include "qhal_mutex.h"
#include "qhal_errorCode.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

oprt_ret Qhal_mutex_init(Qhal_mutex_t *handle)
{
    *handle = malloc(sizeof(pthread_mutex_t));
    if(NULL == handle)
    {
        return OPRT_INVALID_PARM;
    }
    if(0 != pthread_mutex_init(*handle, NULL))
    {
        free(*handle);
        return OPRT_MUTEX_CREAT_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_mutex_lock(Qhal_mutex_t handle)
{
    if(0 != pthread_mutex_lock(handle))
    {
        return OPRT_MUTEX_LOCK_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_mutex_unlock(Qhal_mutex_t handle)
{
    if(0 != pthread_mutex_unlock(handle))
    {
        return OPRT_MUTEX_UNLOCK_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_mutex_release(Qhal_mutex_t handle)
{
    if(0 != pthread_mutex_destroy(handle))
    {
        return OPRT_MUTEX_RELEASE_FAILED;
    }
    free(handle);
    return OPRT_OK;
}
