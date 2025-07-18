/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 */

#include "pcf8575.h"

#define DBG_TAG "PCF8575_TEST"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

static rt_device_t pcf8575_dev = RT_NULL;
static int pcf8575_test(int argc, char **argv)
{
    rt_err_t ret = RT_EOK;
    struct pcf8575c_io_map io_map = {0,0xFFFF};
    if (pcf8575_dev == RT_NULL)
    {
        LOG_RAW("pcf8575 device not found.\n");
        return -RT_ERROR;
    }
    const char *cmd_info[] = {
        "Usage:\n",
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
        if (!rt_strcmp(operator, "ioset"))
        {
            if(argc >=3)
            {
                io_map.value = atoi(argv[2]);
                io_map.mask = 0xFFFF;
                if(argc >=4)
                {
                    io_map.mask = atoi(argv[3]);
                }
                ret = rt_device_control(pcf8575_dev, PCF8575C_CMD_SET_VALUE, &io_map);
            }
        }
        else if (!rt_strcmp(operator, "ioget"))
        {
            if(argc >=3)
            {
                io_map.mask = atoi(argv[2]);
            }
            ret = rt_device_control(pcf8575_dev, PCF8575C_CMD_GET_VALUE, &io_map);
            if(ret == RT_EOK)
            {
                LOG_RAW("ioget value:0x%04X\n", io_map.value);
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
MSH_CMD_EXPORT_ALIAS(pcf8575_test, pcf8575, pcf8575 cmd test);

static int pcf8575_sample(void)
{
    char *dev_name = "pcf8575_1";
    pcf8575_dev = rt_device_find(dev_name);
    if (pcf8575_dev == RT_NULL)
    {
        LOG_E("find dev(%s) failed", dev_name);
        return -RT_ERROR;
    }
    if (rt_device_open(pcf8575_dev, RT_DEVICE_FLAG_RDWR | RT_DEVICE_FLAG_STANDALONE) != RT_EOK)
    {
        LOG_E("open dev(%s) failed", dev_name);
        return -RT_ERROR;
    }
    return 0;
}
// INIT_APP_EXPORT(pcf8575_sample);
