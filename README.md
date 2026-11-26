# 八位数码管动态扫描

**单片机** AT89C51  
**Proteus 保存版本** 8.9  
**原始文件** `作业集/protues作业/01_seg/原理图/01_seg.pdsprj`

## 题目要求

让八位数码管稳定显示预置数字。

## 主要器件与接线

八位共阳数码管，P0 输出段码，P2 输出位选。

## 功能说明

程序逐位送段码、选通、延时和消隐，快速循环形成整行显示。

## 打开与使用

1. 用 Proteus 8.9 打开。 工程文件 [01_seg.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/01_seg/%E5%8E%9F%E7%90%86%E5%9B%BE/01_seg.pdsprj)。
2. 双击主控，在 **Program File** 中选 [动态数码管.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/protues%E4%BD%9C%E4%B8%9A/01_seg/%E4%BB%A3%E7%A0%81/Objects/%E5%8A%A8%E6%80%81%E6%95%B0%E7%A0%81%E7%AE%A1.hex)，路径为 `project/作业集/protues作业/01_seg/代码/Objects/动态数码管.hex`。**Clock Frequency** 为 12 MHz。
3. 运行直接观察八位数字有无缺段，必要时单步查看 P0、P2 的扫描顺序。

工程保存的原 HEX 路径为 `..\代码\Objects\动态数码管.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 248 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
