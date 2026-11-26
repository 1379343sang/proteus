# 51 温湿度上下限报警

**单片机** AT89C52  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/protues作业/04_temphu/原理图/04_temp.pdsprj`

## 题目要求

显示温湿度，并支持设置四个报警阈值。

## 主要器件与接线

DHT11 DATA P1.7；LCD 数据 P0，RS／RW／E 为 P2.7／P2.6／P2.5；蜂鸣器 P2.4，四路报警 LED P2.0–P2.3；按键组 P1.0–P1.3。

## 功能说明

默认温度 10–30°C、湿度 40–70%RH。按键进入设置并修改阈值，读数上超或下超时点亮对应 LED 并鸣响。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [04_temp.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/04_temphu/%E5%8E%9F%E7%90%86%E5%9B%BE/04_temp.pdsprj)。
2. 双击主控，在 **Program File** 中选 [04_temp.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/04_temphu/%E4%BB%A3%E7%A0%81/Objects/04_temp.hex)，路径为 `project/作业集/protues作业/04_temphu/代码/Objects/04_temp.hex`。**Clock Frequency** 为 12 MHz。
3. 先记录正常屏显，进入阈值设置，再分别把温湿度输入调到上下限之外并恢复。

工程保存的原 HEX 路径为 `Project.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,479 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
