#ifndef __PCF8575_H__
#define __PCF8575_H__

#include "stdint.h"

#ifdef __cplusplus
extern "C"
{
#endif

enum pcf8575c_cmd_t
{
    PCF8575C_CMD_SET_VALUE = 0,
    PCF8575C_CMD_GET_VALUE,
    PCF8575C_CMD_GET_VALUE_CACHE,
};

struct pcf8575c_io_map
{
    uint16_t value;
    uint16_t mask;
};

#ifdef __cplusplus
}
#endif
#endif
