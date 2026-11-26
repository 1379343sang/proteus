# 51 数字电压表

**单片机** AT89C52 模型（图面 STC89C52）  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/protues作业/03_AD/原理图/03_AD.pdsprj`

## 题目要求

将模拟输入换算成电压并显示。

## 主要器件与接线

ADC0808 模型（图面 ADC0809）、电位器、四位数码管。ADC 数据 P1；CLOCK／ST／EOC／OE 为 P2.4／P2.5／P2.6／P2.7；P0 段码，P2.0–P2.3 位选。

## 功能说明

Timer0 输出转换时钟，程序等待 EOC 后取样，换算并动态输出含小数点的电压值。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [03_AD.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/03_AD/%E5%8E%9F%E7%90%86%E5%9B%BE/03_AD.pdsprj)。
2. 双击主控，在 **Program File** 中选 [03_AD.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/03_AD/%E4%BB%A3%E7%A0%81/Objects/03_AD.hex)，路径为 `project/作业集/protues作业/03_AD/代码/Objects/03_AD.hex`。**Clock Frequency** 为 12 MHz。
3. 从低到高调节电位器，以虚拟电压表为参照检查显示变化。

工程保存的原 HEX 路径为 `..\代码\Objects\03_AD.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 902 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
