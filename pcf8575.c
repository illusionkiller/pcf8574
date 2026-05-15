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

static struct of_pcf8575_dev of_pcf8575_dev[] = {
    // I2C1 - 8 chips (0x20~0x27) - Channels 1~128
    {.name = "pcf8575_0", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x20, .init_value = 0},
    {.name = "pcf8575_1", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x21, .init_value = 0},
    {.name = "pcf8575_2", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x22, .init_value = 0},
    {.name = "pcf8575_3", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x23, .init_value = 0},
    {.name = "pcf8575_4", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x24, .init_value = 0},
    {.name = "pcf8575_5", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x25, .init_value = 0},
    {.name = "pcf8575_6", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x26, .init_value = 0},
    {.name = "pcf8575_7", .bus_name = "i2c1", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x27, .init_value = 0},
    // I2C2 - 8 chips (0x20~0x27) - Channels 129~256
    {.name = "pcf8575_8", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x20, .init_value = 0},
    {.name = "pcf8575_9", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x21, .init_value = 0},
    {.name = "pcf8575_10", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x22, .init_value = 0},
    {.name = "pcf8575_11", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x23, .init_value = 0},
    {.name = "pcf8575_12", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x24, .init_value = 0},
    {.name = "pcf8575_13", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x25, .init_value = 0},
    {.name = "pcf8575_14", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x26, .init_value = 0},
    {.name = "pcf8575_15", .bus_name = "i2c2", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x27, .init_value = 0},
    // I2C3 - 8 chips (0x20~0x27) - Channels 257~384
    {.name = "pcf8575_16", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x20, .init_value = 0},
    {.name = "pcf8575_17", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x21, .init_value = 0},
    {.name = "pcf8575_18", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x22, .init_value = 0},
    {.name = "pcf8575_19", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x23, .init_value = 0},
    {.name = "pcf8575_20", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x24, .init_value = 0},
    {.name = "pcf8575_21", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x25, .init_value = 0},
    {.name = "pcf8575_22", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x26, .init_value = 0},
    {.name = "pcf8575_23", .bus_name = "i2c3", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x27, .init_value = 0},
    // I2C4 - 8 chips (0x20~0x27) - Channels 385~512
    {.name = "pcf8575_24", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x20, .init_value = 0},
    {.name = "pcf8575_25", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x21, .init_value = 0},
    {.name = "pcf8575_26", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x22, .init_value = 0},
    {.name = "pcf8575_27", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x23, .init_value = 0},
    {.name = "pcf8575_28", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x24, .init_value = 0},
    {.name = "pcf8575_29", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x25, .init_value = 0},
    {.name = "pcf8575_30", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x26, .init_value = 0},
    {.name = "pcf8575_31", .bus_name = "i2c4", .int_pin = PIN_NONE, .pin_mode = PIN_MODE_INPUT, .addr = 0x27, .init_value = 0},
};

static struct pcf8575_dev dev_table[sizeof(of_pcf8575_dev) / sizeof(of_pcf8575_dev[0])] = {0};

static int pcf8575_device_probe(void)
{
    struct pcf8575_dev *dev;
    rt_device_t device = RT_NULL;
    rt_err_t ret = RT_EOK;
    for (int i = 0; i < sizeof(dev_table) / sizeof(dev_table[0]); i++)
    {
        dev = &dev_table[i];
        dev->of = &of_pcf8575_dev[i];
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
