# STM32 直流电机闭环调速

**单片机** STM32F103R6  
**Proteus 保存版本** 8.13  
**原始文件** `作业集/电机/2026课程设计1.pdsprj`

## 题目要求

跟踪设定转速，显示闭环状态。

## 主要器件与接线

L298、编码器电机、LCD12864、按键、蜂鸣器。PB10/PB11 PWM，PB6/PB7 编码器，PA9/PA10 UART，PA12 按键，PB1 蜂鸣器。 LCD 数据 PC0–PC7，CS1／CS2／RS／RW／E 为 PC8–PC12。

## 功能说明

采样编码器计算转速，PID 调节 PWM，串口可设目标并读取遥测。

## 打开与使用

1. 用 Proteus 8.13 打开。 工程文件 [2026课程设计1.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E7%94%B5%E6%9C%BA/2026%E8%AF%BE%E7%A8%8B%E8%AE%BE%E8%AE%A11.pdsprj)。
2. 双击主控，在 **Program File** 中选 [pid3.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E7%94%B5%E6%9C%BA/%E7%94%B5%E6%9C%BA%E8%B0%83%E6%8E%A7/Objects/pid3.hex)，路径为 `project/作业集/电机/电机调控/Objects/pid3.hex`。**Clock Frequency** 为 8 MHz。
3. 启动后观察 LCD，改变目标后比较实际转速和目标，观察驱动输出变化。

工程保存的原 HEX 路径为 `电机调控\Objects\pid3.hex`。

## 编译与验证范围

编译工具为 **Keil MDK-ARM**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 8,400 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
