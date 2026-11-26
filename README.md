# 51 时钟与温度显示

**单片机** AT89C51  
**Proteus 保存版本** 8.6  
**原始文件** `作业集/LCD显示/LCD.pdsprj`

## 题目要求

显示日期、时分秒和温度。

## 主要器件与接线

LCD1602 数据 P3、RS P1.0、E P1.1；DS18B20 DQ P2.0；DS1302 RST／SCLK／IO 分别 P2.1／P2.2／P2.3。

## 功能说明

程序读取 DS1302 和 DS18B20 并更新液晶。操作时以观察和调整温度模型为主。

## 打开与使用

1. 用 Proteus 8.6 打开。 工程文件 [LCD.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/LCD%E6%98%BE%E7%A4%BA/LCD.pdsprj)。
2. 双击主控，在 **Program File** 中选 [Project.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/LCD%E6%98%BE%E7%A4%BA/%E7%A8%8B%E5%BA%8F/Objects/Project.hex)，路径为 `project/作业集/LCD显示/程序/Objects/Project.hex`。**Clock Frequency** 为 12 MHz。
3. 把 MCU 的旧 HEX 路径改为本项目的程序 HEX，运行后确认秒数更新，再调 DS18B20 温度。

工程保存的原 HEX 路径为 `报警器\Objects\Project.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,925 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
