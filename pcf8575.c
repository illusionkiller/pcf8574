/*
 * Copyright (c) 2006-2023, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 */

#include "drv_gpio.h"
#include "pcf8575.h"

// #define DRV_DEBUG
#define LOG_TAG "drv.pcf8575"
#include <drv_log.h>

#ifndef BSP_PCF8575_INSTANCE_COUNT
#define BSP_PCF8575_INSTANCE_COUNT 1
#endif

#ifndef BSP_PCF8575_0_DEVICE_NAME
#define BSP_PCF8575_0_DEVICE_NAME "pcf8575_1"
#define BSP_PCF8575_0_I2C_BUS_NAME "i2c1"
#define BSP_PCF8575_0_I2C_ADDRESS 0x20
#define BSP_PCF8575_0_INT_PIN_NAME "none"
#define BSP_PCF8575_0_INIT_VALUE 0x0
#define BSP_PCF8575_0_PIN_MODE PIN_MODE_INPUT
#endif
#ifndef BSP_PCF8575_1_DEVICE_NAME
#define BSP_PCF8575_1_DEVICE_NAME "pcf8575_2"
#define BSP_PCF8575_1_I2C_BUS_NAME "i2c1"
#define BSP_PCF8575_1_I2C_ADDRESS 0x21
#define BSP_PCF8575_1_INT_PIN_NAME "none"
#define BSP_PCF8575_1_INIT_VALUE 0x0
#define BSP_PCF8575_1_PIN_MODE PIN_MODE_INPUT
#endif

struct of_pcf8575_dev
{
    char *name;
    char *bus_name;
    rt_uint8_t addr;
    rt_base_t int_pin;
    rt_uint16_t init_value;
    int pin_mode;
};

struct pcf8575_dev
{
    struct rt_device parent;
    struct of_pcf8575_dev *of;
    void *bus_dev;
    rt_uint16_t value;
    void *userdata;
};

static rt_err_t pcf8575_read(struct  pcf8575_dev *pcf8575, uint16_t *value)
{
    rt_err_t ret = -RT_ERROR;
    RT_ASSERT(pcf8575 != RT_NULL);
    struct rt_i2c_bus_device *bus = (struct rt_i2c_bus_device *)pcf8575->bus_dev;
    RT_ASSERT(bus != RT_NULL);
    uint8_t bufp[2] = {0};
    if (rt_i2c_master_recv(bus, pcf8575->of->addr, RT_I2C_RD, bufp, 2) >= 2)
    {
        *value = (bufp[1] << 8) | bufp[0];
        ret = RT_EOK;
    }
    return ret;
};


static rt_err_t pcf8575_write(struct  pcf8575_dev *pcf8575, uint16_t value)
{
    rt_err_t ret = -RT_ERROR;
    RT_ASSERT(pcf8575 != RT_NULL);
    struct rt_i2c_bus_device *bus = (struct rt_i2c_bus_device *)pcf8575->bus_dev;
    RT_ASSERT(bus != RT_NULL);
    uint8_t bufp[2] = {0};
    bufp[0] = value & 0xFF;
    bufp[1] = (value >> 8) & 0xFF;
    if (rt_i2c_master_send(bus, pcf8575->of->addr, RT_I2C_WR, bufp, 2) >= 2)
    {
        ret = RT_EOK;
    }
    return ret;
}

static rt_err_t pcf8575_get_value(struct pcf8575_dev *pcf8575, uint16_t *value, uint16_t mask)
{
    RT_ASSERT(pcf8575 != RT_NULL);
    RT_ASSERT(value);
    if (pcf8575_read(pcf8575, &pcf8575->value) == RT_EOK)
    {
        *value = pcf8575->value & mask;
        return RT_EOK;
    }
    return -RT_ERROR;
}

static rt_err_t pcf8575_set_value(struct pcf8575_dev *pcf8575, uint16_t value, uint16_t mask)
{
    RT_ASSERT(pcf8575 != RT_NULL);
    uint16_t current_value = pcf8575->value;
    current_value &= ~mask;
    current_value |= (value & mask);
    if (pcf8575_write(pcf8575, current_value) == RT_EOK)
    {
        pcf8575->value = current_value;
        return RT_EOK;
    }
    return -RT_ERROR;
}

static rt_err_t _pcf8575_device_control(struct rt_device *dev, int cmd, void *args)
{
    struct pcf8575_dev *pcf8575 = (struct pcf8575_dev *)dev;
    rt_err_t ret = RT_EOK;
    RT_ASSERT(pcf8575 != RT_NULL);
    switch (cmd)
    {
    case PCF8575C_CMD_SET_VALUE:
        {
            if(args)
            {
                struct pcf8575c_io_map *map = (struct pcf8575c_io_map *)args;
                ret = pcf8575_set_value(pcf8575, map->value, map->mask);
            }
        }
        break;
        case PCF8575C_CMD_GET_VALUE:
        {
            if(args)
            {
                struct pcf8575c_io_map *map = (struct pcf8575c_io_map *)args;
                ret = pcf8575_get_value(pcf8575, &map->value, map->mask);
            }
        }
        break;
        case PCF8575C_CMD_GET_VALUE_CACHE:
            {
                if(args)
                {
                    struct pcf8575c_io_map *map = (struct pcf8575c_io_map *)args;
                    map->value = pcf8575->value & map->mask;
                }
            }
            break;
    default:
        ret = -RT_ERROR;
        break;
    }
    return ret;
}

static void irq_callback(void *args)
{
    struct pcf8575_dev *pcf8575 = (struct pcf8575_dev *)args;
    RT_ASSERT(pcf8575 != RT_NULL);
    if (pcf8575->parent.rx_indicate)
        pcf8575->parent.rx_indicate(&pcf8575->parent, 1);
}


static rt_err_t pcf8575_open(struct rt_device *dev, rt_uint16_t oflag)
{
    struct pcf8575_dev *pcf8575 = (struct pcf8575_dev *)dev;
    RT_ASSERT(pcf8575 != RT_NULL);
    if ((oflag & RT_DEVICE_FLAG_INT_RX) && (dev->flag & RT_DEVICE_FLAG_INT_RX))
    {
        if(pcf8575->of->int_pin != PIN_NONE)
        {
            rt_pin_mode(pcf8575->of->int_pin, pcf8575->of->pin_mode);
            if(pcf8575->of->pin_mode == PIN_MODE_INPUT)
            {
                rt_pin_attach_irq(pcf8575->of->int_pin, PIN_IRQ_MODE_FALLING, irq_callback, pcf8575);
            }
            else if (pcf8575->of->pin_mode == PIN_MODE_INPUT_PULLDOWN)
            {
                rt_pin_attach_irq(pcf8575->of->int_pin, PIN_IRQ_MODE_RISING, irq_callback, pcf8575);
            }
            else if (pcf8575->of->pin_mode == PIN_MODE_INPUT_PULLUP)
            {
                rt_pin_attach_irq(pcf8575->of->int_pin, PIN_IRQ_MODE_FALLING, irq_callback, pcf8575);
            }
            rt_pin_irq_enable(pcf8575->of->int_pin, RT_TRUE);
        }
    }

    return RT_EOK;
}

static rt_err_t pcf8575_init(struct rt_device *dev)
{
    struct pcf8575_dev *pcf8575 = (struct pcf8575_dev *)dev;
    RT_ASSERT(pcf8575 != RT_NULL);
    pcf8575_write(pcf8575, pcf8575->of->init_value);
    pcf8575->value = pcf8575->of->init_value;
    return RT_EOK;
}

static struct of_pcf8575_dev of_pcf8575_dev[BSP_PCF8575_INSTANCE_COUNT] = {
    {.name = BSP_PCF8575_0_DEVICE_NAME,
     .bus_name = BSP_PCF8575_0_I2C_BUS_NAME,
     .int_pin = PIN_NONE,
     .pin_mode = BSP_PCF8575_0_PIN_MODE,
     .addr = BSP_PCF8575_0_I2C_ADDRESS,
     .init_value = BSP_PCF8575_0_INIT_VALUE},
#if BSP_PCF8575_INSTANCE_COUNT > 1
    {.name = BSP_PCF8575_1_DEVICE_NAME,
     .bus_name = BSP_PCF8575_1_I2C_BUS_NAME,
     .int_pin = PIN_NONE,
     .pin_mode = BSP_PCF8575_1_PIN_MODE,
     .addr = BSP_PCF8575_1_I2C_ADDRESS,
     .init_value = BSP_PCF8575_1_INIT_VALUE},
#endif
};

static struct pcf8575_dev dev_table[BSP_PCF8575_INSTANCE_COUNT] = {0};

static int pcf8575_device_probe(void)
{
    struct pcf8575_dev *dev;
    rt_device_t device = RT_NULL;
    rt_err_t ret = RT_EOK;
    for (int i = 0; i < BSP_PCF8575_INSTANCE_COUNT; i++)
    {
        dev = &dev_table[i];
        dev->of = &of_pcf8575_dev[i];
        const char *int_pin_name = i == 0 ? BSP_PCF8575_0_INT_PIN_NAME : BSP_PCF8575_1_INT_PIN_NAME;
        dev->of->int_pin = (rt_strcmp(int_pin_name, "none") == 0) ? PIN_NONE : rt_pin_get(int_pin_name);
        dev->bus_dev = rt_device_find(dev->of->bus_name);
        RT_ASSERT(dev->bus_dev);
        device = &dev->parent;
        device->init = pcf8575_init;
        device->control = _pcf8575_device_control;
        device->open = pcf8575_open;
        device->type = RT_Device_Class_Char;
        device->user_data = dev;
        rt_device_register(device, dev->of->name, RT_DEVICE_FLAG_INT_RX | RT_DEVICE_FLAG_RDWR | RT_DEVICE_FLAG_STANDALONE);
        LOG_D("%s dev register successfully",dev->of->name)
    }
    return 0;
}
INIT_DEVICE_EXPORT(pcf8575_device_probe);
