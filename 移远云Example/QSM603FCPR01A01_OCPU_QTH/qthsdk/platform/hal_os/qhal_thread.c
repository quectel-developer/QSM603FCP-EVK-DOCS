#include "qhal_thread.h"
#include "qhal_errorCode.h"
#include <pthread.h>

oprt_ret Qhal_thread_create(Qhal_thread_t *thread,
                            char *name,
                            quint32_t stack_size,
                            Qhal_threadPrio_e priority,
                            Qhal_threadFunc_f func,
                            void *arg)
{
    UNUSED(name); /* linux平台不支持设置name */
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, stack_size);
    if (pthread_create((pthread_t *)thread, &attr, (void *)func, arg) != 0)
    {
        return OPRT_THRD_CREAT_FAILED;
    }
    pthread_detach((pthread_t)*thread);

    struct sched_param sched_param;
    sched_param.sched_priority = (uint32_t)priority;
    /* 需要注意，在linux下该API需要root权限 */
    pthread_setschedparam((pthread_t)*thread, SCHED_FIFO, &sched_param);
    return OPRT_OK;
}

oprt_ret Qhal_thread_release(Qhal_thread_t thread)
{
    if ( 0 != pthread_cancel(NULL != thread ? (pthread_t)thread : pthread_self()))
    {
        return OPRT_THRD_RELEASE_FAILED;
    }
    return OPRT_OK;
}
