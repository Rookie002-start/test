# STM32F103C8T6 实板冒烟验证

新工程提供 `stm32f103c8t6` 目标。使用内部 8 MHz HSI、64 KiB Flash 和 20 KiB SRAM。串口控制台为 USART1，PA9 为 TX，PA10 为 RX，默认 `115200 8N1`，无流控。板级配置位于 [boards/others/stm32f103c8t6](../boards/others/stm32f103c8t6/stm32f103c8t6.dts)。引脚和存储规格见 [ST 数据手册](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf)。

## 交叉编译

以下命令在新工程根目录运行。示例使用同级 Zephyr 工作区里的 SDK、Python 环境和 Zephyr 官方 CMSIS、STM32 HAL 模块。

```sh
zephyr_workspace=$(realpath ..)
export ZEPHYR_BASE="$zephyr_workspace/zephyr"
export ZEPHYR_SDK_INSTALL_DIR="$zephyr_workspace/zephyr-sdk-1.0.1"
export PATH="$zephyr_workspace/.venv/bin:$PATH"

/usr/bin/cmake -S apps/reference -B build/stm32f103c8t6 -G Ninja \
  -DBOARD=stm32f103c8t6 -DZEPHYR_TOOLCHAIN_VARIANT=zephyr \
  "-DUSER_CACHE_DIR=$PWD/build/.zephyr-cache" \
  "-DEXTRA_ZEPHYR_MODULES=$zephyr_workspace/modules/hal/cmsis;$zephyr_workspace/modules/hal/stm32" \
  -DCONFIG_NEW_FRAMEWORK_DIAGNOSTICS=y
/usr/bin/cmake --build build/stm32f103c8t6
```

本地 Zephyr 4.4.1 与 CMSIS 5 的 Cortex-M3 寄存器字段命名存在差异。板级 CMake 针对这一组合，仅为 Zephyr 的 `scb.c` 提供编译期别名。

## 用 ST-LINK 和 OpenOCD 烧录

给板卡供电并将 `BOOT0` 置 `0`。ST-LINK 的 `SWDIO` 接 `PA13`，`SWCLK` 接 `PA14`，`GND` 接板卡 `GND`。如果 ST-LINK 有 `VTref` 输入，将它接到板卡的 3.3 V 参考电压。可将探针的 `NRST` 接到板卡 `NRST`。

在新工程根目录运行以下命令。使用带地址的 Intel HEX 文件，OpenOCD 写入后会校验并复位。 [OpenOCD 烧录命令](https://openocd.org/doc/html/Flash-Programming.html)

```sh
openocd -f boards/others/stm32f103c8t6/support/openocd.cfg \
  -c "program build/stm32f103c8t6/zephyr/zephyr.hex verify reset exit"
```

## 串口验收

使用 3.3 V TTL 的 USB 转串口适配器。板卡 `PA9/TX` 接适配器 `RX`，两端 `GND` 相连。若接双向串口，适配器 `TX` 接板卡 `PA10/RX`。板卡已独立供电时，适配器的供电脚留空。

打开串口终端，参数为 `115200 8N1`，无流控，然后按板卡复位键。Linux 上可执行 `screen /dev/ttyUSB0 115200`，设备名以实际枚举结果为准。预期看到 Zephyr 启动信息，以及以下三条应用日志。时间字段以实际板上输出为准。

```text
NewFrameWork startup diagnostics enabled
NewFrameWork reference application started
Control state=NORMAL at=50 ms, sequence=1, temperature=25000 mC, sampled_at=0 ms
```

`NORMAL` 表示应用已从模拟采样线程读到一帧有效样本。默认只在控制状态变化时记录，稳定运行时串口可以保持安静。
