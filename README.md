# 上下左右数风流人物点阵屏（复制目录）

**单片机** AT89C51  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/上下左右数风流人物 (2)/上下左右数风流人物/protues7.5/aa.pdsprj`

## 题目要求

滚动显示汉字字模，支持选择内容和方向。

## 主要器件与接线

红色 LED 点阵、74HC138、74HC595。P0.0–P0.3 行译码，P0.4／P0.7 数据，P0.5 时钟，P0.6 锁存。

## 功能说明

行扫描和移位输出同步形成滚动字样。配套有仿真程序与实物源码，仿真应选 C-仿真 下的 HEX。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [aa.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E4%B8%8A%E4%B8%8B%E5%B7%A6%E5%8F%B3%E6%95%B0%E9%A3%8E%E6%B5%81%E4%BA%BA%E7%89%A9%20%282%29/%E4%B8%8A%E4%B8%8B%E5%B7%A6%E5%8F%B3%E6%95%B0%E9%A3%8E%E6%B5%81%E4%BA%BA%E7%89%A9/protues7.5/aa.pdsprj)。
2. 双击主控，在 **Program File** 中选 [aa.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E4%B8%8A%E4%B8%8B%E5%B7%A6%E5%8F%B3%E6%95%B0%E9%A3%8E%E6%B5%81%E4%BA%BA%E7%89%A9%20%282%29/%E4%B8%8A%E4%B8%8B%E5%B7%A6%E5%8F%B3%E6%95%B0%E9%A3%8E%E6%B5%81%E4%BA%BA%E7%89%A9/C-%E4%BB%BF%E7%9C%9F/aa.hex)，路径为 `project/作业集/上下左右数风流人物 (2)/上下左右数风流人物/C-仿真/aa.hex`。**Clock Frequency** 为 12 MHz。
3. 启动后观察字形是否连续，逐个测试内容和方向键。

工程保存的原 HEX 路径为 `..\C-仿真\aa.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,787 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。 与 [上下左右数风流人物点阵屏](https://github.com/1379343sang/proteus/tree/matrix-scroll-homework) 的原理图相同，独立保留原路径和本目录随附代码。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
