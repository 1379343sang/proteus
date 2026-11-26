# 51 点阵时钟

**单片机** AT89C52  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/LED/protect1.pdsprj`

## 题目要求

用点阵显示文字与走时数字，支持校时和切换方向。

## 主要器件与接线

绿色 8×8 点阵、74HC138。上半屏行数据 P0，下半屏 P2；P3.2 切文字／时间，P3.3 调分，P3.4 调小时，P3.5 切方向。

## 功能说明

用动态扫描刷新字模与时间。源码还包含 UART 接收处理。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [protect1.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/LED/protect1.pdsprj)。
2. 双击主控，在 **Program File** 中选 [51Clock.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/LED/Objects/51Clock.hex)，路径为 `project/作业集/LED/Objects/51Clock.hex`。**Clock Frequency** 为 12 MHz。
3. 启动先观察文字与数字，按 P3.2 对应键切换，再分别测调时、调分和方向键。

工程保存的原 HEX 路径为 `Objects\51Clock.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 2,237 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
