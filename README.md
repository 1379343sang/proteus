# 51 双向滚动点阵屏（DSN 旧档）

**单片机** AT89C51  
**Proteus 保存版本** 未从 DSN 确认，目录线索为 Proteus 7.5  
**原始文件** `Project/aa.DSN`

## 题目要求

以行列扫描输出滚动字模。

## 主要器件与接线

红色 8×8 点阵、74HC138 和 74HC595。配套源码中 P0.0–P0.3 控制译码，P0.4／P0.7 为串行数据，P0.5／P0.6 为移位时钟／锁存。

## 功能说明

同系列固件含滚动方向与内容切换。旧图的按键接线与配套程序需对照。

## 打开与使用

1. 用支持 ISIS DSN 的 Proteus 打开；有原目录 7.5 线索，旧档实际保存版本待确认。 工程文件 [aa.DSN](project/Project/aa.DSN)。
2. 双击主控，在 **Program File** 中选 [aa.hex](project/Project/C-%E4%BB%BF%E7%9C%9F/aa.hex)，路径为 `project/Project/C-仿真/aa.hex`。**Clock Frequency** 为 12 MHz（依据同系列工程，打开时核对）。
3. 用可读取 DSN 的版本打开，重新绑定本分支 HEX，启动后先看各点阵是否完整，再逐个测试按键。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,787 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
