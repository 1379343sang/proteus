# 51 串口查询与中断收发（实验三）

**单片机** AT89C51  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/实验程序/3/实验三.pdsprj`

## 题目要求

演示两种接收方式并给出固定字节应答。

## 主要器件与接线

UART RXD P3.0、TXD P3.1；模式键 P2.4。串口收发双方 TX/RX 交叉连接并共地。

## 功能说明

上电默认中断接收，按键切换查询模式。收到 0x55 时回复 0x41；其余字节没有固定回复。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [实验三.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E5%AE%9E%E9%AA%8C%E7%A8%8B%E5%BA%8F/3/%E5%AE%9E%E9%AA%8C%E4%B8%89.pdsprj)。
2. 双击主控，在 **Program File** 中选 [Project.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E4%B8%B2%E5%8F%A3%E5%8F%91%E9%80%81%E4%B8%8E%E6%8E%A5%E6%94%B6/Objects/Project.hex)，路径为 `project/作业集/串口发送与接收/Objects/Project.hex`。**Clock Frequency** 为 11.0592 MHz。
3. 串口端按 2400 baud、8N1 配置，先发送十六进制 55 检查 41，切换模式后重复。

工程保存的原 HEX 路径为 `Objects\Project.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 366 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。 与 [51 串口查询与中断收发](https://github.com/1379343sang/proteus/tree/uart-poll-interrupt) 的原理图相同，独立保留原路径和本目录随附代码。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
