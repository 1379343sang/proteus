# STM32 电机调速与按键停机

**单片机** STM32F103R6  
**Proteus 保存版本** 8.13  
**原始文件** `作业集/电机控制/电机控制/2026课程设计1.pdsprj`

## 题目要求

闭环调速、串口设参，并核对按键停机功能。

## 主要器件与接线

L298、编码器电机、LCD12864、按键、蜂鸣器。PB10/PB11 PWM，PB6/PB7 编码器，PA9/PA10 UART，PA12 按键，PB1 蜂鸣器。 LCD 数据 PC0–PC7，CS1／CS2／RS／RW／E 为 PC8–PC12。

## 功能说明

配套源码含按键计时及停机处理。运行时计算转速误差，更新 PWM 与显示，并输出转速遥测。

## 打开与使用

1. 用 Proteus 8.13 打开。 工程文件 [2026课程设计1.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E7%94%B5%E6%9C%BA%E6%8E%A7%E5%88%B6/%E7%94%B5%E6%9C%BA%E6%8E%A7%E5%88%B6/2026%E8%AF%BE%E7%A8%8B%E8%AE%BE%E8%AE%A11.pdsprj)。
2. 双击主控，在 **Program File** 中选 [pid3.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E7%94%B5%E6%9C%BA%E6%8E%A7%E5%88%B6/%E7%94%B5%E6%9C%BA%E6%8E%A7%E5%88%B6/pid3/Objects/pid3.hex)，路径为 `project/作业集/电机控制/电机控制/pid3/Objects/pid3.hex`。**Clock Frequency** 为 8 MHz。
3. 设目标速度后观察闭环响应，再按源码定义测试长按与停机，并确认 PWM 回到停止状态。

工程保存的原 HEX 路径为 `pid3\Objects\pid3.hex`。

## 编译与验证范围

编译工具为 **Keil MDK-ARM**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 8,668 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
