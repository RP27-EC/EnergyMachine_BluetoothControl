# 能量机关控制 · 蓝牙版

手机通过 Phyphox 连接 ESP32，再由 ESP32 的 UART2 转发到大疆 C 板。上电后先选择大小符和方向，再启动电机。手机锁屏或断连时，机关继续运行。重连后可查看当前状态或发送停止指令。

| 部分 | 工程入口 |
| --- | --- |
| STM32F407 大疆 C 板 | [F4 Keil 工程](2026_Energy_Mechine_Code_F4/MDK-ARM/2023_Energy_Mechine_Code_F4.uvprojx) |
| DOIT DevKit V1 ESP32 | [ESP-IDF v5.5.6 工程](ESP32_BLE_Bridge/CMakeLists.txt) |
| 手机控制 | [Phyphox 导入二维码](Phyphox/RM-PowerRune-QR.png) · [控制面板文件](Phyphox/RM-PowerRune.phyphox) |

[接线、编译导入和通信协议](docs/蓝牙版接线与协议.md)

**使用完毕后拔掉机关电源和电池。**

## F4 主控板与接线

F4 主控使用大疆 RoboMaster C 型开发板。CAN1 接滑环，CAN2 接 3508 电调。数码管信号接 PWM5，R 标灯信号接 PWM1。ESP32 接 C 板外壳丝印 UART2，对应 STM32 USART1（PA9 TX、PB7 RX）。

## 数码管（WS2812）

- 左侧显示从第一次有效击打到本轮结束的时间。
- 右侧在本轮进行时显示上次击打环数。结束后显示小符总环数或大符平均环数 × 10。

## 与旧版的主要改动

对照基线为 Git 提交 `b02034c`，即双板应用层重构前的源码。

### F4 主控

| 功能 | 源码 |
| --- | --- |
| USART1 中断收发 | [ble_uart.c](2026_Energy_Mechine_Code_F4/Application/Driver/ble_uart.c) |
| 蓝牙指令、大小符模式及状态上报 | [ble_control.c](2026_Energy_Mechine_Code_F4/Application/Modules/ble_control.c) |
| 大小符选靶、命中计数、误击和复位 | [energy_game.c](2026_Energy_Mechine_Code_F4/Application/Modules/energy_game.c) |
| 电机启停、目标转速和输出电流 | [motor_control.c](2026_Energy_Mechine_Code_F4/Application/Modules/motor_control.c) |
| 速度 PID、CAN2 转速反馈和电流帧发送 | [Motor.c](2026_Energy_Mechine_Code_F4/Application/Device/Motor.c) |
| 成绩计时与显示刷新 | [score_display.c](2026_Energy_Mechine_Code_F4/Application/Modules/score_display.c) |

控制任务每轮先处理蓝牙指令，再推进比赛流程、更新电机输出和数码管，最后按周期发送状态。

速度 PID 的参数、误差和输出统一保存在一个结构体中。旧版每轮只保留当轮积分对电流的贡献，当前速度控制入口沿用这一点。默认参数为 `Kp = 18.0`、`Ki = 0.2`、`Kd = 0.0`。大符按正弦曲线计算目标转速，小符的目标转速为 `950 rpm`。

### F1 叶片板

旧版的 `RGB_Control.c` 混合了压力处理、命中判断和不同模式的灯效。现在可以按下面的顺序找代码。

| 环节 | 现在从哪里看 |
| --- | --- |
| 串口收帧并保存十环读数 | [`uart_protocal.c`](2026_Energy_Mechine_Code_F1/Application/uart_protocal/uart_protocal.c) |
| 应用环屏蔽、统计并屏蔽坏环 | [`target_sensor.c`](2026_Energy_Mechine_Code_F1/Application/RGB_Control/target_sensor.c) |
| 判断释放、命中、环数和误击 | [`hit_detection.c`](2026_Energy_Mechine_Code_F1/Application/RGB_Control/hit_detection.c) |
| 分发模式、执行正常灯效和训练／测试灯效 | [`RGB_Control.c`](2026_Energy_Mechine_Code_F1/Application/RGB_Control/RGB_Control.c)、[`rgb_modes.c`](2026_Energy_Mechine_Code_F1/Application/RGB_Control/rgb_modes.c) |

串口解析从旧版的结构体拷贝改成按字节位置读取。沿用旧代码体现的帧布局，先检查 `A5 5A` 起始标记，跳过 6 字节帧头，再按 6～10 环、1～5 环的顺序读取，每环 1 字节。

`Board_Order_info_Init()` 和 `Big_Fu_info_Init()` 从 `Flag_State` 迁入 [`can_protocal.c`](2026_Energy_Mechine_Code_F1/Application/can/can_protocal.c)，仍由 F1 的灯效任务和通信任务在启动时分别调用。CAN 接收沿用 `HAL_CAN_RxFifo0MsgPendingCallback()` → `CAN1_rxDataHandler()` → `Board_RX()`。通信任务每轮仍先发叶片反馈，再判定本轮击打。 [灯效任务](2026_Energy_Mechine_Code_F1/Application/Task/RGB_Control_Task.c) · [通信任务](2026_Energy_Mechine_Code_F1/Application/Task/Communication_Task.c)

### 两板通信

两端原来各自定义板间 CAN ID、指令和反馈字段。现在统一使用 [`Common/energy_protocol.h`](Common/energy_protocol.h) 中的 ID、长度和编解码函数。发送时通过 HAL 句柄指定总线。

| F4 总线 | 方向 | 报文 ID | 内容 |
| --- | --- | --- | --- |
| CAN1 | F4 → 五块 F1 | `0x301～0x305` | 工作状态、颜色、模式等指令，8 字节 |
| CAN1 | 五块 F1 → F4 | `0x101～0x105` | 命中、环数、误击等反馈，7 字节 |
| CAN1 | F4 → 五块 F1 | `0x306` | 环屏蔽模式，值在 `data[0]`，发送帧为 8 字节 |
| CAN2 | F4 → C620 | `0x200` | 电机电流指令，1 号电调使用 `data[0..1]` |
| CAN2 | C620 → F4 | `0x201` | 1 号电调反馈，F4 读取 `data[2..3]` 的转速 |

旧版电机使用 `0x203` 反馈和 `0x200` 帧的第三个电流槽位。当前 F4 工程按 **1 号 C620** 配置，使用 `0x201` 反馈和第一个电流槽位。 [电机 CAN 定义](2026_Energy_Mechine_Code_F4/Application/CAN/CAN_receive.h) · [电流发送调用](2026_Energy_Mechine_Code_F4/Application/Modules/motor_control.c)

### 遥控操作对照

上电默认选择小符。右摇杆向左上切换并重置小符，左摇杆向右上切换并重置大符。下表适用于常规比赛和单点训练。

| 左拨杆 | 小符 | 大符 |
| --- | --- | --- |
| 上档 | 正常灯效，等待命中不限时，击中推进下一片 | 正常灯效，单目，有超时 |
| 中档 | 正常灯效，有超时，击中推进下一片 | 正常灯效，双目，有超时 |
| 下档 | 固定一片反复击打，显示受击环数 | 正常灯效，双目，有超时 |

旧版左拨杆下档也会让大符进入小符单点训练分支。当前单点训练仅在小符下档生效，大符下档走正常双目。灯检与正常灯效的覆盖顺序可在 [`RemoteCommand_UpdateMode()`](2026_Energy_Mechine_Code_F4/Application/Modules/remote_command.c) 查看。

### 清理的旧代码

- F4 原来在 `osKernelStart()` 后调用的两处板间初始化已移除。正常启动由调度器接管，这两处调用执行不到。 [F4 `main.c`](2026_Energy_Mechine_Code_F4/Core/Src/main.c)
- 已清理两板的板间超时占位，以及 F4 只写入、未参与判断的电机离线计数。F4 遥控失联时仍发送零电流并关闭叶片工作状态。F1 在收到 CAN 报文后启动坏环统计。 [F4 失联处理](2026_Energy_Mechine_Code_F4/Application/Task/Device_control.c) · [F1 坏环统计](2026_Energy_Mechine_Code_F1/Application/RGB_Control/target_sensor.c)
- F4 应用层的数学工具头文件归入 [`Application/rp_math`](2026_Energy_Mechine_Code_F4/Application/rp_math)，各模块直接包含所需接口。

### 验证结果

| 检查 | 结果 |
| --- | --- |
| F1 任务与初始化 | 15 组各 12,000 轮的回放与旧版基线一致，初始化测试也通过。 |
| F4 最近一次灯效赋值重构 | 3 组各 12,000 轮的回放与该次重构前一致。 |
| CAN 与共享协议 | F1、F4 各 30,010 轮 CAN 回放通过，共享协议编解码测试通过。 |
| 电机 | 旧 PID 参数下，262,144 组速度与电流回放通过。当前调参后的回放仍使用旧电流指令作为预期值，有一项结果与预期不同。 |
| Keil 全量编译 | F1 为 0 错误、0 警告，F4 为 0 错误、1 条原有的 `DMA_Start` 未使用警告。 |

复测脚本可在 [`tools/`](tools) 找到。F4 用 `python -B tools/test_refactor.py --board F4` 与最早的 `b02034c` 作整轮比较时会报告差异。大符下档模式修正属于已知的行为改动。最近一次灯效赋值重构的回放使用该次重构前的代码作对照。

以上为主机回放和编译结果。本次核对未进行实机试跑。
