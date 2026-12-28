# 使用 Keil MDK 编译本工程

本工程已通过 GCC 工具链完整编译验证；若毕业设计环境使用 Keil MDK5，可按以下步骤配置（源码已做 `__CC_ARM` / `__ARMCC_VERSION` 兼容处理）。

1. 新建工程，Device 选择 `STM32F103C8`，不勾选 CMSIS / STDLIB / HAL（本工程不依赖标准库）。
2. 向工程添加 `Core/Src/` 下全部 `.c` 文件。
3. Options for Target → C/C++ → Include Paths 添加 `Core/Inc`。
4. Options for Target → Linker → 取消 "Use memory layout from Target Dialog"，选择本目录下的 `STM32F103C8TX.sct`。
5. 将本目录下的 `startup_stm32f103xb.s` 加入工程，并移除 Keil 自动生成的同系列启动文件。
6. 勾选 "Create HEX File"，编译即可生成可烧录 hex。

如只需要烧录，可直接使用根目录 `firmware/firmware.hex`，无需配置 Keil。
