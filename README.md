# 555＋CD4017 LED 流水灯

**单片机** 无  
**Proteus 保存版本** 8.15  
**原始文件** `LED/LED_Chaser_Proteus89_Reset_Restored.pdsprj`

## 题目要求

整流稳压供电，十路 LED 循环点亮，并能调速和复位。

## 主要器件与接线

变压器和 1N4007 整流桥接 7806，555 的 OUT（3脚）接 CD4017 的 CLK（14脚），计数输出经限流电阻接 LED，复位端为 15 脚。

## 功能说明

调节 555 定时电位器改变流水速度，按复位键观察流水回到初始位置。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [LED_Chaser_Proteus89_Reset_Restored.pdsprj](project/LED/LED_Chaser_Proteus89_Reset_Restored.pdsprj)。
2. 此工程无需选择 HEX 或设置主控时钟。
3. 启动后看 LED 是否依次点亮，调节电位器后再测试复位。

## 编译与验证范围

编译工具和 HEX 均不适用。已核对工程的器件和版本数据。Proteus 运行验证未执行。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
