# 51 倒计时报警器

**单片机** AT89C51  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/51报警器/warn.pdsprj`

## 题目要求

实现 60 分钟倒计时、暂停和结束报警。

## 主要器件与接线

两组两位共阴数码管。蜂鸣器 P1.0；四个位选 P1.1–P1.4；调试键 P1.5，暂停键 P1.6。

## 功能说明

动态显示分钟与秒。每秒减一，暂停键切换暂停／继续，调试键按 300 秒步长快进。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [warn.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/51%E6%8A%A5%E8%AD%A6%E5%99%A8/warn.pdsprj)。
2. 双击主控，在 **Program File** 中选 [Project.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/51%E6%8A%A5%E8%AD%A6%E5%99%A8/%E6%8A%A5%E8%AD%A6%E5%99%A8/Objects/Project.hex)，路径为 `project/作业集/51报警器/报警器/Objects/Project.hex`。**Clock Frequency** 为 11.0592 MHz。
3. 启动核对 60 分钟初值，按暂停观察数字停住，再继续，使用快进键推进到结束观察蜂鸣器。

工程保存的原 HEX 路径为 `报警器\Objects\Project.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 877 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
