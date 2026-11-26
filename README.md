# STM32 直流电机 PID 调速

**单片机** STM32F103R6  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/pid/2026课程设计.pdsprj`

## 题目要求

用编码器反馈和 PWM 实现目标转速闭环控制。

## 主要器件与接线

L298、编码器电机、LCD12864、蜂鸣器。PB10／PB11 为 PWM，PB6／PB7 为编码器 A/B，PA9／PA10 为 USART1，PA12 为按键、PB1 为蜂鸣器。 LCD 数据 PC0–PC7，CS1／CS2／RS／RW／E 为 PC8–PC12。

## 功能说明

程序周期测速和调节占空比，液晶显示状态，串口可调整目标转速和 PID 参数并读回遥测。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [2026课程设计.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/pid/2026%E8%AF%BE%E7%A8%8B%E8%AE%BE%E8%AE%A1.pdsprj)。
2. 双击主控，在 **Program File** 中选 [pid3.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/pid/pid3/Objects/pid3.hex)，路径为 `project/作业集/pid/pid3/Objects/pid3.hex`。**Clock Frequency** 为 8 MHz。
3. 运行后设置目标转速或按键启动，观察实际转速向目标收敛，再改变目标。串口命令格式在 main.c。

工程保存的原 HEX 路径为 `pid3\Objects\pid3.hex`。

## 编译与验证范围

编译工具为 **Keil MDK-ARM**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 8,524 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
