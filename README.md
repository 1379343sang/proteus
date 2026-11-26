# 实验二 · 数码管倒计时

**单片机** AT89C51  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/实验程序/2/uart.pdsprj`

## 题目要求

显示分秒倒计时并提供暂停、快进操作。

## 主要器件与接线

74HC595、八位数码管、拨码开关、按键。配套源码定义 P1.1–P1.4 为位选、P1.5 调试、P1.6 暂停、P1.0 蜂鸣器信号。

## 功能说明

源码设置 3600 秒初值及 300 秒快进。原图另有 74HC595 和拨码开关，源码信号与实际显示接线有待联合验证。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [uart.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E5%AE%9E%E9%AA%8C%E7%A8%8B%E5%BA%8F/2/uart.pdsprj)。
2. 双击主控，在 **Program File** 中选 [Project.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E5%AE%9E%E9%AA%8C%E7%A8%8B%E5%BA%8F/2/%E5%AE%9E%E9%AA%8C2/Objects/Project.hex)，路径为 `project/作业集/实验程序/2/实验2/Objects/Project.hex`。**Clock Frequency** 为 11.0592 MHz。
3. 选择实验2子目录 HEX，先核对显示，再测试暂停与快进。若显示异常，按位选与移位网络检查对应关系。

工程保存的原 HEX 路径为 `Objects\Project.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 877 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
