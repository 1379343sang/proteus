# STM32 按键计数与定时显示（复制目录）

**单片机** STM32F103R6  
**Proteus 保存版本** 8.13  
**原始文件** `作业集/按键频率 (4)/按键频率/button.pdsprj`

## 题目要求

使用独立按键触发计数，并显示定时窗口。

## 主要器件与接线

两组共阴数码管。PA0–PA6 段码、PA7–PA10 位选；PB0–PB6 为计时段码、PB7/8 位选；PA11 计数、PB10 复位。

## 功能说明

输入消抖后每次计数加 15，程序设定显示窗口 6 秒。复位键用于回到初始状态。

## 打开与使用

1. 用 Proteus 8.13 打开。 工程文件 [button.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E6%8C%89%E9%94%AE%E9%A2%91%E7%8E%87%20%284%29/%E6%8C%89%E9%94%AE%E9%A2%91%E7%8E%87/button.pdsprj)。
2. 双击主控，在 **Program File** 中选 [button_new.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E6%8C%89%E9%94%AE%E9%A2%91%E7%8E%87%20%284%29/%E6%8C%89%E9%94%AE%E9%A2%91%E7%8E%87/button_new/MDK-ARM/button_new/button_new.hex)，路径为 `project/作业集/按键频率 (4)/按键频率/button_new/MDK-ARM/button_new/button_new.hex`。**Clock Frequency** 为 8 MHz。
3. 启动后按计数键一次并观察两组数据，等定时结束后再测复位。

工程保存的原 HEX 路径为 `button_new\MDK-ARM\button_new\button_new.hex`。

## 编译与验证范围

编译工具为 **Keil MDK-ARM**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 3,768 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。 工程包含 STM32 开发模板或 ST 驱动。第三方源文件保留原文件头和随附许可。 与 [STM32 按键计数与定时显示](https://github.com/1379343sang/proteus/tree/stm32-button-timed) 的原理图相同，独立保留原路径和本目录随附代码。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
