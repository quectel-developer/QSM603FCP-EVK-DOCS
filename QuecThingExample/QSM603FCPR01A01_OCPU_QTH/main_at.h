#ifndef __MAINAT_H__
#define __MAINAT_H__

#ifdef __cplusplus
extern "C" {
#endif
#include "stdint.h"
#include <stdbool.h>
#define QL_AT_PARAM_MAX 10

typedef enum
{
    QHAL_AT_TYPE_INT,       /* 数值 */
    QHAL_AT_TYPE_STRING,    /* 字符串 */
    QHAL_AT_TYPE_RAW,       /* 字节流 */
    QHAL_AT_TYPE_PASS,      /* 透传模式 */
} ql_atcmdType_e;

typedef enum
{
    QL_AT_ACTION_UNKOWN = 0,
    QL_AT_ACTION_TEST,  /* TEST */
    QL_AT_ACTION_READ,  /* READ */
    QL_AT_ACTION_WRITE, /* WRITE */
    QL_AT_ACTION_EXEC,  /* EXECUTE */
} Ql_atAction_e;

typedef struct
{
    ql_atcmdType_e type;
    uint8_t *val;
    uint16_t len;
} ql_atcmdParam_t;
typedef struct
{
    int sockFd;
    uint8_t action;
    uint8_t param_count;
    ql_atcmdParam_t params[QL_AT_PARAM_MAX];
} qhal_atcmd_t;

#ifdef __cplusplus
}
#endif
#endif