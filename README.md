# STM32 按键与数码管实验

**单片机** STM32F103R6  
**Proteus 保存版本** 8.13  
**原始文件** `作业集/button.pdsprj`

## 题目要求

按键计数并通过多位数码管显示。

## 主要器件与接线

配套模板以 PA0–PA6 输出段码，PA7–PA10 控制四个位选，PA11 为计数键。

## 功能说明

用模板固件观察按键输入和数码管刷新。此项目保留原来配置的 72 MHz，模板路径见下。

## 打开与使用

1. 用 Proteus 8.13 打开。 工程文件 [button.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/button.pdsprj)。
2. 双击主控，在 **Program File** 中选 [Template.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E6%8C%89%E9%94%AE%E9%A2%91%E7%8E%87/F103ZET6%E5%BC%80%E5%8F%91%E6%9D%BF%E5%B7%A5%E7%A8%8B%E6%A8%A1%E6%9D%BF/OBJ/Template.hex)，路径为 `project/作业集/按键频率/F103ZET6开发板工程模板/OBJ/Template.hex`。**Clock Frequency** 为 72 MHz。
3. 启动后短按计数键，观察显示变化，再验证长按或连按时的实际表现。

工程保存的原 HEX 路径为 `F103ZET6开发板工程模板\OBJ\Template.hex`。

## 编译与验证范围

编译工具为 **Keil MDK-ARM**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 6,256 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。 工程包含 STM32 开发模板或 ST 驱动。第三方源文件保留原文件头和随附许可。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
