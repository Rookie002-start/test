# NodeFlow

基于 Zephyr 的独立 C++20 节点框架。第一阶段的设计和验收标准见 [架构方案](docs/phase-1-architecture.md)。

框架接口位于 `nodeflow` 命名空间。节点、样本通道和周期执行分别由 `node.hpp`、`sample.hpp` 和 `periodic.hpp` 提供。

STM32F103C8T6 的构建、SWD 烧录和串口验收见 [实板冒烟验证](docs/stm32f103c8t6-smoke.md)。

## 构建并运行 `native_sim`

在 Linux 上准备 Zephyr 源码、Python 构建依赖、CMake、Ninja 和宿主机 GCC。激活包含 Zephyr 依赖的 Python 环境，将 `ZEPHYR_BASE` 指向 Zephyr 源码根目录，然后在本工程根目录执行以下命令。

```sh
cmake -S apps/reference -B build/native_sim -GNinja \
  -DBOARD=native_sim/native/64 -DZEPHYR_TOOLCHAIN_VARIANT=host
cmake --build build/native_sim
./build/native_sim/zephyr/zephyr.exe -stop_at=0.1
```

默认配置下，模拟节点每 100 ms 采样，应用在独立线程中每 50 ms 检查一次。应用首次进入 `NORMAL` 时会打印样本的序号、温度和单调时钟采样时间。64 位目标使用宿主机工具链。在具备 32 位构建环境时，可以将板型改为 `native_sim`。

在独立的构建目录启用框架启动诊断。

```sh
cmake -S apps/reference -B build/native_sim-diagnostics -GNinja \
  -DBOARD=native_sim/native/64 -DZEPHYR_TOOLCHAIN_VARIANT=host \
  -DCONFIG_NEW_FRAMEWORK_DIAGNOSTICS=y
cmake --build build/native_sim-diagnostics
./build/native_sim-diagnostics/zephyr/zephyr.exe -stop_at=0.1
```

开启后，`main()` 调用节点管理器，诊断节点会在应用启动消息之前打印 `NewFrameWork startup diagnostics enabled`。链接器按注册宏中的十进制 `order` 排序，范围为 0 到 65535。同序号按节点 ID 排序。管理器完成所有初始化之后才启动节点。

## 验证节点启动和故障清理

```sh
cmake -S tests/node_manager -B build/node-manager -GNinja \
  -DBOARD=native_sim/native/64 -DZEPHYR_TOOLCHAIN_VARIANT=host
cmake --build build/node-manager
./build/node-manager/zephyr/zephyr.exe
```

测试分别注入初始化失败和启动失败，检查原始错误码及逆序清理，并验证清理后可以再次启动。

## 验证最新样本通道

```sh
cmake -S tests/sample_channel -B build/sample-channel -GNinja \
  -DBOARD=native_sim/native/64 -DZEPHYR_TOOLCHAIN_VARIANT=host
cmake --build build/sample-channel
./build/sample-channel/zephyr/zephyr.exe
```

测试检查首次发布前返回 `-ENODATA`、首次发布后的完整读取，以及连续发布后读取的温度、序号和时间戳均来自最新一帧。

## 验证周期超期与采样恢复

使用默认的 100 ms 采样周期、50 ms 检查周期和 300 ms 样本有效窗口。启用故障注入后，采样线程在发布第 3 帧后暂停 450 ms。

```sh
cmake -S apps/reference -B build/native_sim-stall -GNinja \
  -DBOARD=native_sim/native/64 -DZEPHYR_TOOLCHAIN_VARIANT=host \
  -DCONFIG_REFERENCE_SIM_INJECT_STALL=y
cmake --build build/native_sim-stall
./build/native_sim-stall/zephyr/zephyr.exe -stop_at=1.2
```

默认配置下，日志应依次显示 50 ms 进入 `NORMAL`，550 ms 因样本过期进入 `PRESET`，采样跳过 4 次触发并在原定的 700 ms 恢复，750 ms 的应用检查读到新样本后回到 `NORMAL`。

周期测试单独验证超期后的连续触发仍对齐原周期，以及恰好到达触发点时立即执行。

```sh
cmake -S tests/periodic -B build/periodic -GNinja \
  -DBOARD=native_sim/native/64 -DZEPHYR_TOOLCHAIN_VARIANT=host
cmake --build build/periodic
./build/periodic/zephyr/zephyr.exe
```
