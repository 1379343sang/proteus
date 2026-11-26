# 51 万年历与环境监测（8.6）

**单片机** AT89C52  
**Proteus 保存版本** 8.6  
**原始文件** `作业集/万年历/万年历.pdsprj`

## 题目要求

查看时间和环境数据，可按阈值控制风扇及照明。

## 主要器件与接线

DS1302 的 RST／SCLK／IO 接 P2.1／P2.2／P2.3。LCD 数据 P3，RS/E 为 P1.0/P1.1。ADC 控制 P2.5–P2.7，风扇 P1.2、灯 P1.3，P2.4 切页。另有 DHT11。

## 功能说明

时间与环境页面可切换。独立按键调整温度、光照阈值，风扇和指示灯随判断结果更新。

## 打开与使用

1. 用 Proteus 8.6 打开。 工程文件 [万年历.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E4%B8%87%E5%B9%B4%E5%8E%86/%E4%B8%87%E5%B9%B4%E5%8E%86.pdsprj)。
2. 双击主控，在 **Program File** 中选 [time.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E4%B8%87%E5%B9%B4%E5%8E%86/project/time.hex)，路径为 `project/作业集/万年历/project/time.hex`。**Clock Frequency** 为 12 MHz。
3. 运行先查走时，再切环境页，调传感器输入和阈值观察输出。

工程保存的原 HEX 路径为 `project\time.hex`。

## 编译与验证范围

编译工具为 **Keil C51 工程系的配套固件**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 2,410 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
