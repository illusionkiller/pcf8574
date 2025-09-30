/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 */

#include "pcf8575.h"
#include "stdlib.h"

#define DBG_TAG "PCF8575_TEST"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

rt_device_t pcf8575_dev[2] = {RT_NULL, RT_NULL};
static int pcf8575_test(int argc, char **argv)
{
    rt_err_t ret = RT_EOK;
    struct pcf8575c_io_map io_map = {0,0xFFFF};
    static rt_device_t dev = RT_NULL;
    const char *cmd_info[] = {
        "Usage:\n",
        "pcf select [0/1]                 -select pcf8575 device by index\n"
        "pcf ioset [value][mask]          -set pcf8575 io value by mask\n"
        "pcf ioget [mask]                 -get pcf8575 io value by mask\n"
        "\n"};
    if (argc < 2)
    {
        for (int i = 0; i < sizeof(cmd_info) / sizeof(char *); i++)
        {
            LOG_RAW(cmd_info[i]);
        }
        ret = -RT_ERROR;
    }
    else
    {
        const char *operator = argv[1];
        int index = 0;
        if (!rt_strcmp(operator, "select"))
        {
            if(argc >=3)
            {
                index = atoi(argv[2]);
                if(index >= 0 && index < 2)
                {
                    dev = pcf8575_dev[index];
                }
            }
        }
        else if (!rt_strcmp(operator, "ioset"))
        {
            if(dev)
            {
                if (argc >= 3)
                {
                    io_map.value = atoi(argv[2]);
                    io_map.mask = 0xFFFF;
                    if (argc >= 4)
                    {
                        io_map.mask = atoi(argv[3]);
                    }
                    ret = rt_device_control(dev, PCF8575C_CMD_SET_VALUE, &io_map);
                }
            }
        }
        else if (!rt_strcmp(operator, "ioget"))
        {
            if(dev)
            {
                if (argc >= 3)
                {
                    io_map.mask = atoi(argv[2]);
                }
                ret = rt_device_control(dev, PCF8575C_CMD_GET_VALUE, &io_map);
                if (ret == RT_EOK)
                {
                    LOG_RAW("ioget value:0x%04X\n", io_map.value);
                }
            }

        }
        else 
        {
            LOG_RAW("No supported command.\n");
            ret = -RT_ERROR;
        }
    }
    return ret;
}
MSH_CMD_EXPORT_ALIAS(pcf8575_test, pcf, pcf8575 cmd test);

static int pcf8575_sample(void)
{
    char *dev_name[] = {"pcf8575_1", "pcf8575_2"};
    for(int i = 0; i < 2; i++)
    {
        pcf8575_dev[i] = rt_device_find(dev_name[i]);
        if (pcf8575_dev[i] == RT_NULL)
        {
            LOG_E("find dev(%s) failed", dev_name[i]);
        }
        else
        {
            if (rt_device_open(pcf8575_dev[i], RT_DEVICE_FLAG_RDWR | RT_DEVICE_FLAG_STANDALONE) != RT_EOK)
            {
                LOG_E("open dev(%s) failed", dev_name[i]);
                return -RT_ERROR;
            }
        }
    }
    return 0;
}
INIT_APP_EXPORT(pcf8575_sample);
