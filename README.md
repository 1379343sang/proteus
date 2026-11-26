# 51 万年历与环境监测（9.0）

**单片机** AT89C52  
**Proteus 保存版本** 9.0  
**原始文件** `作业集/万年历.pdsprj`

## 题目要求

在 9.0 工程中保留时间显示、温湿度和光照测量电路。

## 主要器件与接线

DS1302、LCD1602、DHT11、ADC0808、风扇与指示灯。同系列源码 LCD 用 P3、P1.0／P1.1，RTC 用 P2.1–P2.3，输出用 P1.2／P1.3。

## 功能说明

适用同系列 time.hex。显示切换和联动仍需用此版本工程单独验证。

## 打开与使用

1. 用 Proteus 9.0 打开。 工程文件 [万年历.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E4%B8%87%E5%B9%B4%E5%8E%86.pdsprj)。
2. 双击主控，在 **Program File** 中选 [time.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E4%B8%87%E5%B9%B4%E5%8E%86/project/time.hex)，路径为 `project/作业集/万年历/project/time.hex`。**Clock Frequency** 为 12 MHz。
3. 选择附带的同系列 HEX，启动后检查走时、传感器变化及阈值联动。

工程保存的原 HEX 路径为 `project\time.hex`。

## 编译与验证范围

编译工具为 **Keil C51 工程系的配套固件**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 2,410 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
