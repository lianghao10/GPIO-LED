# STM32MP157 按键 KEY0 控制 LED 灯 DS1 编程与排错总结

本文档整理自正点原子 **STM32MP157** 开发板（标准版 / Mini 版）嵌入式 Linux 实践记录，完整总结了使用按键 `KEY0` 控制绿色用户灯 `DS1` 亮灭的**硬件分析、编程实现、交叉编译、MobaXterm 传输及上板排错全过程**。

> **控制目标**：`DS1` 初始状态为熄灭；按下 `KEY0` 时 `DS1` 点亮；松开 `KEY0` 时 `DS1` 熄灭。

---

## 一、开发板资源与硬件引脚分析

### 1. 正点原子 STM32MP157 资源概览
- **主控芯片**：`STM32MP157DAA1`（双核 Cortex-A7 @ 800MHz + 单核 Cortex-M4 @ 209MHz）
- **存储与网络**：1GB DDR3L + 8GB eMMC、RTL8211F 千兆以太网 PHY、24MHz 有源晶振 / 32.768kHz 无源晶振
- **底板基础交互**：3 个用户按键（`KEY0`、`KEY1`、`WK_UP`）、2 个用户 LED（`DS0` 红色、`DS1` 绿色）、有源蜂鸣器、复位键、USB 转串口（Type-C / CH340C / UART4）、USB OTG、TF 卡槽等
- **配套软件**：U-Boot 2020.01、Linux 5.4.31 内核、BusyBox/Buildroot/Yocto/Ubuntu 根文件系统，以及 Cortex-M4 裸机 / FreeRTOS 例程

### 2. KEY0 与 DS1 引脚定义

标准版与 Mini 版的按键及 LED 引脚定义一致：

| 器件 | 引脚 | Linux GPIO 编号（`base + offset`） | 硬件电平特性 | 出厂内核驱动对应节点 |
| :--- | :--- | :--- | :--- | :--- |
| **KEY0** | `PG3` | `96 + 3 = 99`（`GPIOG` base = 96） | 按下低电平 `0`，松开高电平 `1` | `/dev/input/event1`（`platform-gpio-keys-event`） |
| **DS1（绿灯）** | `PF3` | `80 + 3 = 83`（`GPIOF` base = 80） | 低电平 `0` 点亮，高电平 `1` 熄灭 | `/sys/class/leds/user-led` |

---

## 二、开发与排错全过程总结

整个实验过程依次经历了 **5 个典型卡点**，排查脉络如下：

### 卡点 1：编译报错 `fatal error: gpiod.h: No such file or directory`
- **原因**：宿主机使用的是 Ubuntu 基础交叉编译器 `/usr/bin/arm-linux-gnueabihf-gcc`，仅包含标准 C 库（glibc）与基础头文件，不含 `libgpiod` 头文件与库（也没有指定带 `libgpiod` 的 SDK sysroot）。
- **解决**：
  - 方案 A：若已安装正点原子/ST 官方 SDK，编译时加载环境脚本或通过 `--sysroot` / `-I` / `-L` 指定 `gpiod.h` 路径；
  - 方案 B（快速绕过）：改用只依赖标准 C 头文件的 Linux sysfs（`/sys/class/gpio`）方案，不再依赖 `-lgpiod`。

### 卡点 2：Windows + MobaXterm 传文件到开发板受阻（`rz` 无效 / `Retry 0: NAK on sector`）
- **现象**：在开发板终端 `ls` 仅看到 `shell` 目录，`rz` 命令不起作用，串口传输还可能出现 `Retry 0: NAK on sector`（接收端校验拒收并重试）。
- **原因**：精简根文件系统未安装 `lrzsz`，或纯串口（COM 口）连接不支持 SFTP 面板，串口高速传输也易丢包校验失败。
- **解决**：
  - **SSH / 网线连接**：直接使用 MobaXterm 左侧 **SFTP 面板**将文件拖拽至 `/tmp` 或 `/home/root`；
  - **纯串口连接**：通过 FAT32 U 盘挂载拷贝（`mount /dev/sda1 /mnt/usb && cp /mnt/usb/key_led /tmp/`），或在开发板自带 `gcc` 时直接粘贴源码板端编译；
  - 遇到 `NAK on sector` 时检查线缆质量、确认波特率/流控一致或改用 U 盘/SFTP。

### 卡点 3：上板运行报 ``/lib/libc.so.6: version `GLIBC_2.34' not found``
- **原因**：宿主机 Ubuntu 的交叉编译器默认动态链接了较新版本的 `glibc`（2.34+），而开发板出厂 Linux 根文件系统中的 `/lib/libc.so.6` 版本较旧。
- **解决**：编译时添加 **`-static`** 静态链接参数，将所需 C 库静态打包进可执行文件：
  ```bash
  arm-linux-gnueabihf-gcc -static key_led.c -o key_led
  ```

### 卡点 4：静态编译后运行报 `设置 GPIO 方向失败: No such file or directory`
- **排查过程**：
  1. 检查 `/sys/class/gpio/gpiochip*/label`、`base`、`ngpio`，确认 `GPIOF` base 为 `80`（`PF3 = 83`）、`GPIOG` base 为 `96`（`PG3 = 99`），GPIO 编号本身无误。
  2. 检查 `/sys/class/leds/` 与 `/dev/input/by-path/`：
     - `/dev/input/by-path/platform-gpio-keys-event -> ../event1`
     - `/sys/class/leds/user-led`、`sys-led`、`beep`
- **真正根因**：开发板出厂 Linux 内核自带的 `gpio-keys` 和 `leds-gpio` 驱动**已经提前占用了 `PG3` 和 `PF3`**，因此用户态尝试向 `/sys/class/gpio/export` 导出 83 / 99 号引脚会被内核拒绝，导致 `gpio83`/`gpio99` 目录未能创建，进而打开 `direction` 文件报 `No such file or directory`。

### 卡点 5：最终解决方案——直接使用内核已暴露的标准子系统接口
无需修改设备树或卸载内核驱动，直接通过标准输入子系统（`input`）和 LED 子系统（`leds`）控制即可：
- 读取按键事件：`/dev/input/event1`（`struct input_event`，`ev.type == EV_KEY`：`1` 表示按下，`0` 表示松开）
- 控制绿灯 `DS1`：`/sys/class/leds/user-led/brightness`（写 `1` 点亮，写 `0` 熄灭）

---

## 三、最终推荐方案：快速上手步骤

### 1. 在开发板终端验证 LED 节点
```bash
# 如 LED 默认在闪烁（如 heartbeat），可先关闭触发器
echo none > /sys/class/leds/user-led/trigger

# 测试点亮与熄灭（确认亮的是绿灯 DS1；若亮红灯则改用 sys-led）
echo 1 > /sys/class/leds/user-led/brightness
echo 0 > /sys/class/leds/user-led/brightness
```

### 2. 在 Ubuntu 宿主机静态交叉编译
使用本仓库中的 [`src/key_led_input.c`](./src/key_led_input.c)：
```bash
arm-linux-gnueabihf-gcc -static src/key_led_input.c -o key_led
```

### 3. 传至开发板并运行
通过 MobaXterm（SFTP 拖拽 / `scp` / U 盘）将 `key_led` 传到开发板 `/tmp/key_led`，然后执行：
```bash
chmod +x /tmp/key_led
/tmp/key_led
```
- **预期现象**：程序启动后 `DS1` 初始为熄灭状态；按住 `KEY0` 时绿灯 `DS1` 点亮，松开 `KEY0` 时熄灭；按 `Ctrl + C` 退出程序。

---

## 四、仓库文件说明

| 文件路径 | 说明 | 适用场景 |
| :--- | :--- | :--- |
| [`src/key_led_input.c`](./src/key_led_input.c) | **最终推荐版**：基于 `/dev/input/event1` 与 `/sys/class/leds/user-led/brightness` | 出厂 Linux 系统直接运行，无需改设备树 |
| [`src/key_led_sysfs.c`](./src/key_led_sysfs.c) | 基于 `/sys/class/gpio`（sysfs，PF3=83 / PG3=99）的标准 C 实现 | 设备树未占用对应引脚、且无 `libgpiod` 环境时 |
| [`src/key_led_gpiod.c`](./src/key_led_gpiod.c) | 基于 `libgpiod` 字符设备接口的 Linux 用户态实现 | 具备 `libgpiod` SDK 且引脚未被内核驱动占用时 |
| [`src/key_led_m4_hal.c`](./src/key_led_m4_hal.c) | Cortex-M4 裸机实现（STM32Cube HAL 库） | 在 M4 内核运行裸机实验时参考 |

---

## 五、补充注意事项

1. **按键过滤**：`src/key_led_input.c` 默认响应 `/dev/input/event1` 上的所有 `EV_KEY` 事件；如果板子上其他按键也挂载在 `event1` 下且希望**仅响应 `KEY0`**，可在读取事件时打印 `ev.code` 确认 `KEY0` 对应的键值，并在 `if` 判断中加上 `ev.code == <KEY0键值>`。
2. **默认触发器冲突**：若程序运行前 `user-led` 正处于心跳闪烁状态，请先执行 `echo none > /sys/class/leds/user-led/trigger` 取消内核默认触发器。
3. **引脚复用提示**：硬件上 `PF3` 与 `PG3` 在部分外设复用场景可能与其他总线共用，如改用底层 GPIO 或 M4 裸机开发需确认无外设冲突。
