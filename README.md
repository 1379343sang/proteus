# STM32 温湿度监测与风扇控制

**单片机** STM32F103C8  
**Proteus 保存版本** 8.15  
**原始文件** `作业集/new  test/新工程.pdsprj`

## 题目要求

采集、显示并上传温湿度，按设定值控制风扇和提示输出。

## 主要器件与接线

DHT11、I²C OLED12864、继电器、电机和蜂鸣器。OLED SCL PB8、SDA PB9；风扇 PB10；页面／选择／加／减为 PB15／PB11／PB12／PB0。

## 功能说明

支持切页和参数调整，程序按条件更新风扇、LED 和蜂鸣器，并通过 UART 上传温湿度。

## 打开与使用

1. 用 Proteus 8.15 打开。 工程文件 [新工程.pdsprj](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/new%20%20test/%E6%96%B0%E5%B7%A5%E7%A8%8B.pdsprj)。
2. 双击主控，在 **Program File** 中选 [test121.hex](project/%E4%BD%9C%E4%B8%9A%E9%9B%86/new%20%20test/test121/test121/MDK-ARM/test121/test121.hex)，路径为 `project/作业集/new  test/test121/test121/MDK-ARM/test121/test121.hex`。**Clock Frequency** 为 先保留 MCU 模型默认时钟属性，系统时钟由固件初始化。
3. 加载 test121.hex 后启动，用页面和设置键操作，再改变 DHT11 的温湿度输入，观察继电器和屏显。

工程保存的原 HEX 路径为 `..\Desktop\作业集\new  test\test121\test121\MDK-ARM\test121\test121.hex`。

## 编译与验证范围

编译工具为 **Keil MDK-ARM**。本次整理未重新编译，Proteus 运行验证未执行。 已检查随附 Intel HEX 的记录校验和、结束记录及数据长度，包含 10,856 字节有效记录。

## 项目来源

来自用户提供的本地工程及同目录资料。项目作者及外部参考未在现有资料中确认。 工程包含 STM32 开发模板或 ST 驱动。第三方源文件保留原文件头和随附许可。

[返回 proteus 项目总目录](https://github.com/1379343sang/proteus/tree/proteus)
