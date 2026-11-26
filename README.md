# 鱼缸定时供氧与缺水报警

**单片机** AT89C52  
**Proteus 保存版本** 9.0  
**原始文件** `扫码系统/saoma.pdsprj`

## 题目要求

按设定的供氧时长、休息时长循环运行，缺水时立即退出循环并报警。

## 主要器件与接线

LCD1602 D0–D7→P3，RS→P1.0、E→P1.1，RW 接地。蜂鸣器 P1.2，指示灯 P1.3，水位 P2.1，供氧输出 P2.2。设置切换 P2.4，加减 P1.4／P1.5，总开关 P1.6。

## 功能说明

默认供氧 10 秒、休息 20 秒。LCD 显示水位、告警、开关和剩余秒数。缺水持续约 200 ms 后停机报警，恢复正常水位后清除报警，需手动重新开启。

## 打开与使用

1. 用 Proteus 9.0 打开。 工程文件 [saoma.pdsprj](project/%E6%89%AB%E7%A0%81%E7%B3%BB%E7%BB%9F/saoma.pdsprj)。
2. 双击主控，在 **Program File** 中选 [water_level.hex](project/%E6%89%AB%E7%A0%81%E7%B3%BB%E7%BB%9F/water_level.hex)，路径为 `project/扫码系统/water_level.hex`。**Clock Frequency** 为 12 MHz。
3. 先将水位拨到正常（P2.1 低），按设置键选供氧或休息时长并用加减键调整，再开循环。运行中切到缺水，观察停机和提示。

工程保存的原 HEX 路径为 `..\..\water_level_v2\water_level.hex`。

## 编译与验证范围

编译工具为 **Keil µVision / C51**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 1,913 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
