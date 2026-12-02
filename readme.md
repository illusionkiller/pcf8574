## PCF8574/PCF8575 驱动实例配置

本驱动以 RT-Thread 设备形式注册 PCF8575（兼容 PCF8574 系列接口），通过 I2C 读写扩展器的 IO。配置入口位于 `board/Kconfig` 的 **Board extended module Drivers → Enable PCF857x I/O expander driver**。

### 配置步骤

1. 在 RT-Thread Studio/Env 的 `menuconfig` 中启用 **Enable PCF857x I/O expander driver**。该选项会同时选择 I2C 和 I2C1；如果使用其他 I2C 总线，请将实例的 **I2C bus name** 改为板级注册的总线设备名。
2. 设置 **PCF857x instance count**（1 或 2），并逐个配置实例：
   - **device name**：RT-Thread 设备名，供应用或 shell 选择，例如 `pcf8575_1`。
   - **I2C bus name**：I2C 总线设备名，默认 `i2c1`。
   - **I2C address**：7 位地址，范围 `0x20`～`0x27`，须与芯片地址脚一致。两实例不能使用相同地址。
   - **interrupt pin name**：板级 PIN 名称；不使用中断时填 `none`。使用中断时填写已注册的 PIN 名称。
   - **initial output value**：设备初始化时写入的 16 位值。PCF8575 IO 为准双向结构；作为输入使用的位应写 1 以释放引脚，作为低电平输出的位写 0。
   - **interrupt pin mode**：仅配置中断输入脚模式：`1` 普通输入、`2` 上拉输入、`3` 下拉输入。驱动按该模式选择中断边沿。
3. 需要 FinSH 命令测试时启用 **Enable PCF857x shell test commands**。此选项依赖 `RT_USING_FINSH`，启用后可使用 `pcf` 命令。
4. 保存配置并重新编译、烧录。启动时驱动会查找配置的 I2C 总线并注册设备；因此对应总线驱动也必须已启用。

实例数量、设备名和总线等配置由 Kconfig 生成到 `rtconfig.h`。也可以直接修改对应的 `BSP_PCF8575_*` 宏；通常建议通过 `menuconfig` 配置，避免手动改动在重新生成配置时丢失。

### FinSH 测试命令

启用测试命令后，在控制台执行：

```text
pcf select pcf8575_1
pcf ioget
pcf ioset 1 1
pcf ioset 0 1
pcf ioget 1
```

以上命令依次选择设备、读取全部 IO、置位 bit0、清除 bit0，并读取 bit0。

`ioset` 的格式为 `pcf ioset <value> [mask]`，`ioget` 的格式为 `pcf ioget [mask]`。省略 mask 时默认为 `0xFFFF`（全部 16 位）。测试命令使用 `atoi()` 解析参数，因此数值请使用十进制输入；例如全位掩码输入 `65535`。写入时 mask 中为 1 的位会更新为 value 对应位，其余位保持原值。

如果配置了两个实例，可再次执行 `pcf select <device_name>` 切换设备。调试时若设备未注册，先确认 I2C 总线名、设备地址、实例数量与硬件连接匹配。