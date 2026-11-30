# 能量机关控制

**用了记得拔掉插头电源和电池！！！（一直通电会减少灯板寿命）**
---
* 将左拨杆处于中间，刚进入时能量机关处于小符模式

* 想要电机转或者不转，就将右拨杆从中间位置拨为下面位置

## 小符模式

* 将左拨杆处于中间，刚进入时能量机关处于小符模式

* 将右摇杆往左上拨，会进入且重置小符模式
---
| 遥控器 | 效果 |
|---|---|
| 右拨杆处于中间 | 亮蓝色，初始不转 |
| 右拨杆处于下面 | 亮蓝色，初始直接转动 |
| 右拨杆处于上面 | 亮红色 |
| 左拨杆处于上面 | 无时间限制一直亮直到你打中 |
| 左拨杆处于下面 | 一直亮某一个并受击打显示环数 |
---
## 大符模式

* 将左摇杆往右上拨，会进入或重置大符模式

* 左摇杆在左上：正常模式；左摇杆在左下：靶环塌陷1~3环；左摇杆右下：靶环塌陷1~6环；
---
| 遥控器 | 效果 |
|---|---|
| 右拨杆处于中间 | 亮蓝色，初始不转 |
| 右拨杆处于下面 | 亮蓝色，初始直接转动 |
| 右拨杆处于上面 | 亮红色 |
| 左拨杆处于上面 | 以大符模式速度转，但是只亮一个灯 |
---

## 特殊形态

### 灯光检测

将左摇杆往下拨，且现在并非靶环塌陷模式，则会进入灯光检测模式

## 数码管（WS2812）

- 左边显示你从第一次击打开始的时间，直到你击打结束
- 右边在击打完成前显示上次击打环数，击打完后小符显示总环数，大符显示平均环数*10（因为没有小数点）

## Add

本来左拨杆上面和下面分别为灯光全灭和击打检测模式，现因为视觉调试进行修改

## 与旧版的主要改动

对照基线为 Git 提交 `b02034c`，即双板应用层重构前的完整源码。

### F4 主控

旧版的 [`Device_control.c`](2026_Energy_Mechine_Code_F4/Application/Task/Device_control.c) 把遥控、选靶、电机和成绩显示写在同一个任务里。现在任务负责安排调用顺序，各环节的实现放在 `Application/Modules`。

| 功能 | 现在从哪里看 |
| --- | --- |
| 大小符选靶、命中计数、误击和复位 | [`energy_game.c`](2026_Energy_Mechine_Code_F4/Application/Modules/energy_game.c) |
| 摇杆切大小符、拨杆选单目或双目、灯检与环屏蔽 | [`remote_command.c`](2026_Energy_Mechine_Code_F4/Application/Modules/remote_command.c) |
| 电机启停、目标转速和输出电流 | [`motor_control.c`](2026_Energy_Mechine_Code_F4/Application/Modules/motor_control.c) |
| 速度 PID、CAN2 转速反馈和电流帧发送 | [`Motor.c`](2026_Energy_Mechine_Code_F4/Application/Device/Motor.c) |
| 成绩计时、环数汇总后送显和显示刷新 | [`score_display.c`](2026_Energy_Mechine_Code_F4/Application/Modules/score_display.c) |

遥控在线时，一轮控制按下面的顺序执行。

```text
EnergyGame_Step()
  → MotorControl_UpdateSwitch()
  → RemoteCommand_SelectGameMode()
  → MotorControl_Step()
  → RemoteCommand_UpdateMode()
  → ScoreDisplay_Step(dt_s)
```

遥控模块更新 `game_state.is_big`、`game_state.is_small` 和 `dual_target_enabled`。切换大小符的当轮，电机使用新模式计算转速，赛局从下一轮开始使用新模式。写叶片灯效模式时统一调用 `RemoteCommand_SetBoardMode()`，协议中的正常比赛模式为 `ENERGY_MODE_NORMAL`（3）。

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
| 电机 | 262,144 组速度与电流回放通过。 |
| Keil 全量编译 | F1 为 0 错误、0 警告，F4 为 0 错误、1 条原有的 `DMA_Start` 未使用警告。 |

复测脚本可在 [`tools/`](tools) 找到。F4 用 `python -B tools/test_refactor.py --board F4` 与最早的 `b02034c` 作整轮比较时会报告差异。大符下档模式修正属于已知的行为改动。最近一次灯效赋值重构的回放使用该次重构前的代码作对照。

以上为主机回放和编译结果。本次核对未进行实机试跑。
