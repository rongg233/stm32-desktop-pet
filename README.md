# STM32 电子桌宠（毕业设计可烧录工程）

基于 **STM32F103C8T6** 的电子桌宠完整源码与预编译固件，组装好硬件后可直接烧录 `firmware/firmware.hex` 使用，无需配置开发环境。

## 已实现功能（对照设计要求）

| 要求 | 实现情况 |
|---|---|
| 硬件搭建、软件设计与调试 | 裸机寄存器级驱动，无外部 HAL 依赖，一键编译 |
| ≥4 种状态及对应动画 | 7 种：待机（眨眼/呼吸）、开心（跳跃/爱心）、进食（咀嚼/饭团）、饥饿（委屈/泪滴/气泡）、睡眠（闭眼/Zzz）、久坐提醒（闪红框/感叹号/声音）、设置模式 |
| 按键/触摸交互 | 4 路 TTP223 电容触摸：喂食、互动、模式、确认，支持短按/长按 |
| 虚拟属性随时间与操作变化 | `hunger` 饥饿值、`mood` 心情值，随时间自动变化，喂食/互动改变属性，屏幕顶部实时进度条显示 |
| 久坐提醒时间设置 | 15/30/45/60 分钟可选，到时蜂鸣器旋律 + 闪红框 + 表情提示，任意触摸解除 |
| 断电重启恢复 | AT24C02 双 Bank 备份 + CRC8 校验，保存属性/提醒间隔/时间戳，上电按离线时长补算属性 |
| 特色 | 图形动画 + 优先级状态机；行缓冲局部刷新解决 F103 RAM 不足；答辩演示加速模式 |

## 器材清单（简表，逐线接线见 [docs/WIRING.md](docs/WIRING.md)）

| 器材 | 数量 | 连接 MCU |
|---|---|---|
| STM32F103C8T6 最小系统板 | 1 | — |
| 1.44" TFT LCD（ST7735S，128×128，SPI） | 1 | PA4/PA5/PA7、PB0/PB1/PB2 |
| TTP223 电容触摸模块 | 4 | PA0、PA1、PA2、PA3 |
| 无源蜂鸣器 + S8050 + 1kΩ | 1 | PB8（TIM4_CH3 PWM） |
| AT24C02 I2C EEPROM 模块 | 1 | PB6(SCL)、PB7(SDA) |
| DS1302 RTC 模块（+4.7kΩ 上拉） | 1 | PB12(CLK)、PB13(DAT)、PB14(RST) |
| USB 5V 供电 / AMS1117-3.3V | 1 | 所有模块共地 |
| ST-Link V2（下载调试） | 1 | PA13/PA14/3.3V/GND |

## 最快开始：直接烧录固件

`firmware/firmware.hex` 是已编译验证的完整固件（Flash 占用约 11.5KB / 64KB，RAM 约 2.1KB / 20KB）。

1. 按 `docs/WIRING.md` 接好线，确认所有模块 **共地**、供电为 **3.3V**（TFT 与蜂鸣器可接 5V 但信号线电平不超过 3.3V）。
2. ST-Link 连接：`SWDIO → PA13`、`SWCLK → PA14`、`3.3V → 3.3V`、`GND → GND`。**BOOT0 接 GND**。
3. 打开 ST-Link Utility 或 STM32CubeProgrammer，选择 ST-LINK，载入 `firmware/firmware.hex`，点击 Download/Program。
4. 若使用串口下载（FlyMCU 等）：BOOT0 接 3.3V、BOOT1 接 GND，串口接 PA9(TX)/PA10(RX)，烧录后把 **BOOT0 改回 GND** 并复位。

上电后屏幕先显示初始化画面，待 TTP223 自校准约 0.7 秒后进入待机动画。

## 操作方法

| 操作 | 功能 |
|---|---|
| 短按「喂食」(PA0) | 饥饿值 -25、心情 +5，播放进食动画与欢快提示音 |
| 短按「互动」(PA1) | 心情 +15，播放跳跃爱心动画 |
| 短按「模式」(PA2) | 进入设置模式后循环切换提醒间隔 15/30/45/60 分钟 |
| 长按「模式」(PA2, >1.2s) | 进入 / 退出设置模式 |
| 短按「确认」(PA3) | 唤醒 / 确认 / 退出设置 / 互动反馈 |
| 长按「确认」(PA3, >1.2s) | **切换演示加速模式**（屏幕显示 DEMO，属性与久坐计时 12 倍速），答辩演示必备 |
| 久坐提醒时任意短按 | 解除提醒，重新计时 |

**断电恢复验证**：喂食几次 → 断开 USB 几分钟 → 重新上电，饥饿值/心情值/提醒间隔应恢复，并按离线时间结算。

## 从源码编译

需要 ARM GCC 工具链（推荐 [xPack ARM GCC](https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases)）与 make（Windows 用 `mingw32-make`，Git Bash / MSYS2 用 `make`）：

```bash
export PATH="<arm-none-eabi-gcc/bin 目录>:$PATH"
make all          # 或 Windows CMD: build.bat
```

生成 `build/firmware.hex`、`build/firmware.bin`，并自动复制到 `firmware/`。
仓库还内置 GitHub Actions（`.github/workflows/build-firmware.yml`）：每次修改源码推送后会自动编译并把最新 `firmware/firmware.hex` 与 `firmware/firmware.bin` 提交回 `main` 分支，也可在 Actions 页面手动触发 `Build Firmware`。
Keil MDK 用户请参考 [MDK-ARM/KEIL_SETUP.md](MDK-ARM/KEIL_SETUP.md)。

## 显示异常排查

若上电白屏、颜色反相或画面镜像，修改 `Core/Inc/tft_st7735.h` 中两个宏后重新编译：

```c
#define ST7735_INVERSION   1      /* 颜色反相时改为 0 */
#define ST7735_MADCTL_VAL  0xC0U  /* 可试 0x00 / 0x70 / 0xA0 等方向值 */
```

串口调试：USART1（PA9/PA10）115200bps，可看到 `FEED`、`PLAY`、`SIT REMIND`、`EEPROM restored` 等事件日志。

## 目录结构

```
├── firmware/firmware.hex|bin   # 预编译固件，直接烧录
├── Core/Inc/                   # 寄存器定义与各模块头文件
├── Core/Src/                   # 全部驱动与应用源码
│   ├── main.c                  # 主循环
│   ├── system.c                # 72MHz 时钟、SysTick、串口打印
│   ├── tft_st7735.c            # ST7735S 驱动、绘图与 5x7 字库
│   ├── pet_anim.c              # 7 种状态表情动画
│   ├── pet_app.c               # 属性模型、状态机、EEPROM 双区存储
│   ├── touch_ttp223.c          # 4 路触摸扫描、消抖、长短按
│   ├── buzzer.c                # TIM4 PWM 旋律播放
│   ├── eeprom_24c02.c          # 软件 I2C + AT24C02 读写
│   └── rtc_ds1302.c            # DS1302 实时时钟与时间戳
├── startup/                    # GCC 启动文件
├── linker/                     # Flash/RAM 链接脚本
├── MDK-ARM/                    # Keil 启动文件与配置说明
└── docs/WIRING.md              # 详细接线表与故障排查
```
