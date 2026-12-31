#include "main_at.h"
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <stdbool.h>
#include "qhal_atcmd.h"
#include "quos_tools.h"
#define APP_AT_SOCKET_PORT 39999
#define APP_AT_RECV_MAX 5000

typedef struct
{
    char *cmd;
    void (*cb)(qhal_atcmd_t *cmd);
} atCmdTable_t;

static atCmdTable_t table[] =
    {
        QHAL_AT_TABLE
        {NULL, NULL}};

extern void qthsdk_main(void);
int McuFd[5];
bool atCmd_passMode(int sockFd, int dataLen, quint8_t *data)
{
    int len =0;
    int32_t timeoutSum = 10;
    send(sockFd, (const quint8_t *)"\r\n>", strlen("\r\n>"), 0);
    while (len < dataLen)
    {
        int ret = read(sockFd, data + len, dataLen - len);
        if(ret < 0)
        {
            return FALSE;
        }
        else if (0 == ret)
        {
            sleep(1);
            timeoutSum--;
            if(0 == timeoutSum)
            {
                return FALSE;
            }
        }
        else
        {
            len += ret;
        }
    }
    return TRUE;
}

void atCmd_urc(char *buf, uint32_t len)
{
    uint32_t i;
    for(i = 0; i<sizeof(McuFd)/sizeof(McuFd[0]);i++)
    {
        if(-1 != McuFd[i])
        {
            send(McuFd[i], buf, len, 0);
        }
    }
}
static bool atCmd_argExtract(char *src, qhal_atcmd_t *cmd)
{
    char *args[QL_AT_PARAM_MAX];
    uint32_t argNum = 0;
    char *p = src;
    bool argFlag = false;
    do
    {
        bool isStr = false;
        args[argNum] = p;
        if ('"' == *p)
        {
            while ((p = strstr(p + 1, "\"")))
            {
                p++;
                if ('\0' == *p || ',' == *p )
                {
                    isStr = true;
                    break;
                }
            }
        }
        else
        {
            p = strstr(p, ",");
        }
        argFlag = false;
        if (p && ',' == *p)
        {
            *p++ = '\0';
            argFlag = true;
        }
        if (isStr)
        {
            cmd->params[argNum].type = QHAL_AT_TYPE_STRING;
            cmd->params[argNum].val = (uint8_t *)Quos_stringRemoveMarks(args[argNum]);
            cmd->params[argNum].len = strlen(args[argNum]);
        }
        else
        {
            if (true == Quos_stringCheck(&args[argNum]['-' == args[argNum][0] ? 1 : 0], strlen(&args[argNum]['-' == args[argNum][0] ? 1 : 0]), QUOS_CHAR_09))
            {
                cmd->params[argNum].type = QHAL_AT_TYPE_INT;
                cmd->params[argNum].val = (uint8_t *)args[argNum];
                cmd->params[argNum].len = strlen(args[argNum]);
            }
            else
            {
                cmd->params[argNum].type = QHAL_AT_TYPE_RAW;
                cmd->params[argNum].val = (uint8_t *)args[argNum];
                cmd->params[argNum].len = strlen(args[argNum]);
            }
        }
        argNum++;
    } while (argNum < QL_AT_PARAM_MAX && p && *p != '\0');
    cmd->param_count = argNum;

    if (argFlag)
    {
        return false;
    }

    return true;
}

static void atCmd_analyze(int sockFd, char *buf, int len)
{
#define AT_HEAD "AT+"
    bool isCmdFlag = false;
    char *rd = buf;
    if (0 != strncasecmp(rd, AT_HEAD, strlen(AT_HEAD)))
    {
        return;
    }
    else if ('\n' != rd[len - 1])
    {
        send(sockFd, (const uint8_t *)"ERROR\r\n", strlen("ERROR\r\n"), 0);
        return;
    }
    rd[len - 1] = 0;
    len--;
    if ('\r' == rd[len - 1])
    {
        rd[len - 1] = 0;
        len--;
    }
    rd += strlen(AT_HEAD);
    uint32_t i = 0;
    while (table[i].cmd)
    {
        if (NULL == table[i].cb || 0 != strncmp(rd, table[i].cmd, strlen(table[i].cmd)))
        {
            i++;
            continue;
        }
        isCmdFlag = true;
        rd += strlen(table[i].cmd);
        qhal_atcmd_t cmd;
        memset(&cmd, 0, sizeof(cmd));
        cmd.param_count = 0;
        cmd.sockFd = sockFd;
        cmd.action = QL_AT_ACTION_UNKOWN;
        if ('=' == rd[0])
        {
            if ('?' == rd[1] && '\0' == rd[2])
            {
                cmd.action = QL_AT_ACTION_TEST;
            }
            else if ('\0' != rd[1])
            {
                if (!atCmd_argExtract(rd + 1, &cmd))
                {
                    send(sockFd, (const uint8_t *)"ERROR\r\n", strlen("ERROR\r\n"), 0);
                    return;
                }
                cmd.action = QL_AT_ACTION_WRITE;
            }
        }
        else if ('?' == rd[0] && '\0' == rd[1])
        {
            cmd.action = QL_AT_ACTION_READ;
        }
        else if ('\0' == rd[0])
        {
            cmd.action = QL_AT_ACTION_EXEC;
        }
        if (QL_AT_ACTION_UNKOWN != cmd.action)
        {
            printf("[%s] action[%d] count[%d]\n", table[i].cmd, cmd.action, cmd.param_count);
            uint32_t param_index;
            for(param_index=0; param_index< cmd.param_count; param_index++)
            {
                printf("type[%d] len[%04d]%s\n", cmd.params[param_index].type, cmd.params[param_index].len, cmd.params[param_index].val);
            }
            table[i].cb(&cmd);
        }
        else
        {
            send(sockFd, (const uint8_t *)"ERROR\r\n", strlen("ERROR\r\n"), 0);
        }
        i++;
    }
    if (!isCmdFlag)
    {
        send(sockFd, (const uint8_t *)"ERROR\r\n", strlen("ERROR\r\n"), 0);
    }
}

void *atSocketNodeTask(void *arg)
{
    int sockFd = (int)(pointer_t)arg;
    printf("sockFd:%d\n", sockFd);
    while (1)
    {
        fd_set rset;
        fd_set eset;
        FD_ZERO(&rset);
        FD_ZERO(&eset);
        FD_SET(sockFd, &rset);
        FD_SET(sockFd, &eset);
        int result = select(sockFd + 1, &rset, NULL, &eset, NULL);
        if (result < 0 || FD_ISSET(sockFd, &eset))
        {
            break;
        }
        else if (result > 0)
        {
            uint8_t buf[4096];
            int32_t bufLen = read(sockFd, buf, sizeof(buf));
            if (bufLen > 0)
            {
                atCmd_analyze(sockFd, (char*)buf, bufLen);
            }
            else
            {
                break;
            }
        }
    }
    shutdown(sockFd, 2);
    close(sockFd);
    uint32_t i;
    for(i = 0; i<sizeof(McuFd)/sizeof(McuFd[0]);i++)
    {
        if(sockFd == McuFd[i])
        {
            McuFd[i] = -1;
            break;
        }
    }
    return NULL;
}
void *atSocketListenTask(void *arg)
{
    int sockFd = (int)(pointer_t)arg;
    while (1)
    {
        int clientSockFd = accept(sockFd, NULL, NULL);
        if (clientSockFd >= 0)
        {
            uint32_t i;
            for(i = 0; i<sizeof(McuFd)/sizeof(McuFd[0]);i++)
            {
                if(-1 == McuFd[i])
                {
                    pthread_t pthreadId;
                    if (0 != pthread_create(&pthreadId, NULL, atSocketNodeTask, (void *)(pointer_t)clientSockFd))
                    {
                        close(clientSockFd);
                    }
                    else
                    {
                        McuFd[i] = clientSockFd;
                    }   
                    pthread_detach(pthreadId);                 
                    break;
                }
            }
        }
    }
    return NULL;
}
int main(void)
{
    signal(SIGPIPE, SIG_IGN);
    uint32_t i;
    for(i = 0; i<sizeof(McuFd)/sizeof(McuFd[0]);i++)
    {
        McuFd[i] = -1;
    }
    int sockFd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockFd < 0)
    {
        printf("1\n");
        return -1;
    }
    /* 3. 允许端口复用 */
    int size = 1;
    struct sockaddr_in addrIn = {0};
    addrIn.sin_family = AF_INET;
    addrIn.sin_addr.s_addr = INADDR_ANY;
    addrIn.sin_port = htons(APP_AT_SOCKET_PORT);
    
    if (setsockopt(sockFd, SOL_SOCKET, SO_REUSEADDR, &size, sizeof(int)) < 0 ||
        bind(sockFd, (struct sockaddr *)&addrIn, sizeof(addrIn)) == -1 || 
        listen(sockFd, sizeof(McuFd)/sizeof(McuFd[0])) == -1)
    {
        close(sockFd);
        printf("2\n");
        return -1;
    }
    pthread_t pthreadId;
    if (0 != pthread_create(&pthreadId, NULL, atSocketListenTask, (void *)(pointer_t)sockFd))
    {
        close(sockFd);
        printf("3\n");
        return -1;
    }
    pthread_detach(pthreadId);
    qthsdk_main();
    while (1)
    {
        sleep(1);
    }
}
