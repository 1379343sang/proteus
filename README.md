# 51 数码管反应游戏机

**单片机** AT89C52  
**Proteus 保存版本** 8.6  
**原始文件** `作业集/简易游戏机/原理图/game.pdsprj`

## 题目要求

在八位数码管上滚动显示图案，让玩家按键消除目标并计分。

## 主要器件与接线

八位数码管、ADC0808、电位器、LED 和蜂鸣器。P2.0 为开始键，P2.1–P2.4 为四个方向键，P2.5–P2.7 为 ADC 控制。

## 功能说明

图案按节拍移动，玩家对最右目标选择对应键。电位器控制移动间隔，蜂鸣器和指示灯提供反馈。

## 打开与使用

1. 用 Proteus 8.6 打开。 工程文件 [game.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E7%AE%80%E6%98%93%E6%B8%B8%E6%88%8F%E6%9C%BA/%E5%8E%9F%E7%90%86%E5%9B%BE/game.pdsprj)。
2. 双击主控，在 **Program File** 中选 [Project.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/%E7%AE%80%E6%98%93%E6%B8%B8%E6%88%8F%E6%9C%BA/%E4%BB%A3%E7%A0%81/Objects/Project.hex)，路径为 `project/作业集/简易游戏机/代码/Objects/Project.hex`。**Clock Frequency** 为 12 MHz。
3. 按开始，匹配图案并观察分数，再通过调电位器检查难度改变。

工程保存的原 HEX 路径为 `..\代码\Objects\Project.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,662 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
