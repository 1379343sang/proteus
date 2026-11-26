# 51 双向滚动点阵屏

**单片机** AT89C51  
**Proteus 保存版本** 8.6  
**原始文件** `Project/aa.pdsprj`

## 题目要求

滚动显示三组字模，按键切换内容和方向。

## 主要器件与接线

红色 8×8 点阵、74HC138 和 74HC595。P0.0–P0.3 驱动行译码，P0.4／P0.7 传输上下半屏数据，P0.5 为移位时钟，P0.6 锁存。

## 功能说明

定时器提供滚动节拍，主循环扫描点阵。一个键切换方向，一个键切换内容并从组首开始。

## 打开与使用

1. 用 Proteus 8.6 打开。 工程文件 [aa.pdsprj](project/Project/aa.pdsprj)。
2. 双击主控，在 **Program File** 中选 [aa.hex](project/Project/C-%E4%BB%BF%E7%9C%9F/aa.hex)，路径为 `project/Project/C-仿真/aa.hex`。**Clock Frequency** 为 12 MHz。
3. 运行后观察滚动，分别按两个键核对方向反转与三组循环。

工程保存的原 HEX 路径为 `C-仿真\aa.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,787 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
