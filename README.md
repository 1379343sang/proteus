# 温湿度与光照双屏显示

**单片机** AT89C52  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/protues作业/02_LCD/原理图/02_LCD.pdsprj`

## 题目要求

同时显示温湿度和模拟光照。

## 主要器件与接线

DHT11、ADC0808、LCD1602、数码管。LCD 数据 P3，RS／E 为 P1.0／P1.1；ADC EOC／START-ALE／OE 为 P2.5／P2.6／P2.7；两位选 P2.0、P1.2。

## 功能说明

DHT11 读数和 ADC 多次采样后更新屏幕。数码管在采样间隙继续刷新。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [02_LCD.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/02_LCD/%E5%8E%9F%E7%90%86%E5%9B%BE/02_LCD.pdsprj)。
2. 双击主控，在 **Program File** 中选 [LCD万年历.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/02_LCD/project/%E4%BB%A3%E7%A0%81/Objects/LCD%E4%B8%87%E5%B9%B4%E5%8E%86.hex)，路径为 `project/作业集/protues作业/02_LCD/project/代码/Objects/LCD万年历.hex`。**Clock Frequency** 为 12 MHz。
3. 重新选择本分支 HEX，运行后调 DHT11 和电位器，检查显示数值随输入改变。

工程保存的原 HEX 路径为 `..\..\..\..\..\..\..\..\..\Desktop\作业集\protues作业\02_LCD\project\代码\Objects\LCD万年历.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,966 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
