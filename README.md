# 鱼缸控制（8.6 备份）

**单片机** AT89C52  
**Proteus 保存版本** 8.6  
**原始文件** `扫码系统/Project Backups/yugang [Proteus 8.6].pdsprj`

## 题目要求

保留早期鱼缸控制工程。

## 主要器件与接线

AT89C52、LCD1602、蜂鸣器以及供氧输出。旧图水位和按键网络以工程接线为准。

## 功能说明

此工程为早期备份，具体按键映射和供氧逻辑需与同期固件对应。

## 打开与使用

1. 用 Proteus 8.6 打开。 工程文件 [yugang [Proteus 8.6].pdsprj](project/%E6%89%AB%E7%A0%81%E7%B3%BB%E7%BB%9F/Project%20Backups/yugang%20%5BProteus%208.6%5D.pdsprj)。
2. 找到对应固件后在主控的 **Program File** 中加载，时钟设置为 12 MHz。
3. 取得同期 HEX 后测试水位及供氧。成品分支附有后来版本的 water_level.hex。

工程保存的原 HEX 路径为 `..\..\water_level_v2\water_level.hex`。

## 编译与验证范围

编译工具为 **待核实（缺少配套构建工程或固件）**。本次整理未重新编译，Proteus 运行验证未执行。 已核对工程结构；缺少可确认匹配的 HEX。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。 来自原目录中带有明确版本标记的备份。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
