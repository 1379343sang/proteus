# 实验一 · 可反向 LED 流水灯

**单片机** AT89C51  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/实验程序/1/uart.pdsprj`

## 题目要求

让八路 LED 顺序点亮，并由开关控制方向。

## 主要器件与接线

P1.0–P1.7 接 LED，P3.2 读方向开关。

## 功能说明

单个亮灯以软件延时步进。开关高电平时灯号递增，低电平时递减，均循环到另一端。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [uart.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E5%AE%9E%E9%AA%8C%E7%A8%8B%E5%BA%8F/1/uart.pdsprj)。
2. 双击主控，在 **Program File** 中选 [Project.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E5%AE%9E%E9%AA%8C%E7%A8%8B%E5%BA%8F/1/%E6%8A%A5%E8%AD%A6%E5%99%A8/Objects/Project.hex)，路径为 `project/作业集/实验程序/1/报警器/Objects/Project.hex`。**Clock Frequency** 为 11.0592 MHz。
3. 将 HEX 指向报警器子目录中的实际文件，启动后拨动方向开关确认反向。

工程保存的原 HEX 路径为 `Objects\Project.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 95 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
