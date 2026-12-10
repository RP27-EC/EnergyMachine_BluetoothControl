# 双板应用层重构与验收

## 基线与范围

原代码基线：`b02034c`，包含用户此前的格式化与参数修复。后续修改位于
`refactor/energy-application` 分支，每个阶段独立提交。

主要范围为两个工程的 Application，以及共享协议、Keil 源文件注册和验证工具。
Core 的 RTOS 任务、HAL 驱动、PWM/DMA 实现均未重构。

## 协议契约

共享定义位于 `Common/energy_protocol.h`，只依赖标准整数类型。
两个 MCU 工程直接引用同一份定义，无需手工同步两份结构体。
编码按字段明确写入字节，业务状态增加成员不自动扩大报文。

| 方向 | 标准帧 ID | DLC | 字节顺序 |
| --- | --- | --- | --- |
| F1 → F4 | 0x101～0x105 | 7 | Color, Last_Color, Hit_LED_state, Single_Hit_State, Ring_number, hit_wrong, fb_hitted_so_shutdown |
| F4 → F1 | 0x301～0x305 | 8 | hitted_so_shutdown, enable_ready, Board_Work, Set_Color, Total_ring_number, Small_or_Big, mode, Big_group_number |
| F4 → F1 | 0x306 | 8 | ring_mode, 0, 0, 0, 0, 0, 0, 0 |

F4 发送仍先自增计数器，再以模 5 结果选板，因此首次发给索引 1 的板；
计数达到 30000 后保持原有清零顺序。环模式仍只在变化时发送，发送失败时
没有新增重试。解析现在明确使用参数传入的缓冲区；实际 HAL 路径与旧版一致。

已有协议类型名与公开入口保留，便于逐端升级。不得把新增本地诊断状态直接塞入
线上结构体。真正需要扩展协议时，应另做两端共同评审和兼容测试。

## 模块职责与状态

### F1

| 文件 | 职责 | 状态所有权 |
| --- | --- | --- |
| RGB_Control/RGB_Control.c | 正常比赛灯效、模式分发与最终装载 | 当前颜色、模式与正常显示缓存 |
| RGB_Control/target_sensor.c | 十环采样、塌陷与故障屏蔽 | 私有 SensorHealthState；采样 Rings_Key |
| RGB_Control/hit_detection.c | 释放、武装、有效击打、误击及记录冲突处理 | 私有 HitDetectionState；Rings_Key_record |
| RGB_Control/rgb_modes.c | 灯光测试、传感器测试、单点训练显示 | 私有 SingleScoreState |
| RGB_Control/rgb_state.h | 上述模块间的内部接口 | 不作为外部业务的通用状态仓库 |

原有 `char` 采样类型、采样顺序、环优先级、计数阈值和模式切换时的复位行为保留。
释放判定仍先读上一轮采样，再执行新采样。没有顺手把它改成“更合理”的新算法。
传感器故障诊断完成后保持原有不再重检行为。

### F4

以下路径以 F4 的 `Application/` 为根。`Task/` 放自定义 FreeRTOS 任务，`Modules/` 放主控任务调用的业务模块。

| 文件 | 职责 | 状态所有权 |
| --- | --- | --- |
| Task/Command_send_task.c | 轮流向五片叶片下发 CAN 指令，环屏蔽模式变化时发送 | 读取应用层的 ring_mode |
| Task/Device_control.c | 保留任务入口、离线分支和调用顺序 | 外部仍使用的 usTms、cnt_ms、ring_mode |
| Modules/energy_game.c | 目标激活、大小符阶段、得分和复位 | GameState |
| Modules/motor_control.c | 启停、方向、曲线相位、速度目标、PID 调用 | MotorState |
| Modules/remote_command.c | 模式与颜色选择、遥控意图解释 | 原先持久化的开关缓存 |
| Modules/score_display.c | 比赛计时、取整、显示与缓存 | DisplayState |
| Modules/control_state.h | 四个业务模块共用的状态定义 | 当前仍有明确的跨模块读写 |
| Modules/control_modules.h | 控制模块使用的公共头文件和模式常量 | 提供模块共用定义 |

原 `test_yes_1/2/3` 分别改为 `timeout_enabled`、`advance_on_hit`、
`dual_target_enabled`。它们有独立的组合含义，没有强行合成单一模式枚举。

任务调用顺序保持：游戏推进 → 电机与速度模式处理 → 遥控模式更新 → 成绩显示。
因此部分遥控设置仍在下一轮影响游戏逻辑。此次未改变这种时序。

这是一轮渐进拆分：游戏流程和击打判定内部仍保留较长分支；GameState 与
DisplayState 仍在内部头文件共享。后续若进一步收紧访问权，必须继续用行为
基线保护，不能把本次结果描述为完全解耦的状态机。

## 初始化与清理

五块叶片重复初始化改为循环，第一块 Board_Work 为 1，其余为 0。
`Board_Order_info_Init` 未覆盖 Big_group_number 的原行为保留。
未将启动初始化与运行复位合并为无差别 memset。

源码检索后清理了无读取路径的 ucSec、rings_cnt、display_mode，以及无引用的
NOT_WORKING_NUM。调试观察应使用现有状态结构体中的字段；旧变量名不再存在。
原中文注释按原文件编码移动，未进行全库编码转换。

后续电机反馈清理：`motor_measure_t` 仅保留速度 PID 实际读取的 `speed_rpm`。
移除未使用的 given_current、buf_idx、fited_angle、msg_cnt，移除仅写入未读取的
real_current、hall，并移除最终结果没有业务读取的 angle、last_angle、offset_angle、
round_cnt、total_angle 及相应计算。这改变了调试器可观察到的历史字段集合，但不改变
当前速度闭环消费的反馈和控制报文。此结构体没有按内存布局发送，CAN 帧格式不变。
`test_motor.py` 将全部 65536 种速度编码分别送入原版与当前实际电机解析、PID 和发送
函数，比较反馈转速与 CAN 输出；不以简化版 PID 替身代替这一检查。

## 自动验证

以下命令使用维护者工作区中的测试脚本，记录当时在 Windows PowerShell 中的复测方法。

```powershell
.\tools\verify-refactor.ps1
```

若脚本策略阻止执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\verify-refactor.ps1
```

需要 Python、PATH 中的 GCC、Clang-Format（或 VS Code C/C++ 扩展自带版本），以及
Keil ARMCC 5。Keil 路径默认为 `D:\Keil_C51\UV4\UV4.exe`，可用 `-Uv` 覆盖。
`-SkipFirmware` 只运行主机测试和格式检查，不代表固件编译已通过。
构建日志在 `%TEMP%\energy-refactor-build`，脚本默认完整重建两端。

| 检查 | 覆盖 |
| --- | --- |
| test_refactor.py | 从 Git 基线提取原代码，与当前模块实际 C 代码分别编译运行；F1 五种板号各三组、F4 三组，每组 12000 步 |
| test_communication.py | 实际业务收发函数，含 30000 计数回绕、板号范围、轮询顺序、字段字节、环模式发送和独立接收缓冲区 |
| test_initialization.py | 非零内存下重复初始化，比较包括未覆盖字段在内的字节结果 |
| test_motor.py | 全部 65536 种转速编码，真实电机解析、PID 和 CAN 打包的新旧对比 |
| tests/protocol_test.c | 不同值的固定报文样本、编解码字段顺序及五板 ID 映射 |
| Clang-Format | 两个 Application、Common、tests 中所有 C/H |
| Keil | 两端实际工程源文件与链接集成 |

主机测试使用记录型 HAL/LED/PID/RTOS 替身，比较状态、命令和调用序列。
它不验证真实 PWM 输出、传感器电气特性、PID 闭环或调度竞争。
F1 五种板号由主机测试覆盖；本轮实际 Keil 工程使用 Config.h 中当前板号。

基线完整编译：F1 为 0 错误、0 警告；F4 为 0 错误、3 警告。
其中两条是任务文件缺少结尾换行，整理后消除；DMA_Start 未引用警告属于原有驱动。

本轮最终统一验证入口执行成功：F1 完整重建 0 错误、0 警告，F4 完整重建
0 错误、1 警告。18 组业务输入合计 216000 步与基线一致；两端各 30010 次
CAN 循环及初始化、固定字节样本、格式检查通过。另在临时生成的主机测试代码中
分别跳过采样调用和显示调用，确认比较器会检出差异；没有修改工作区源码。

独立只读审查未发现阻断问题，并检查了提取前后代码顺序和 Keil 文件注册。
当前链接器已知调用链估计：F1 Communication 为 96 字节，任务配置 512 字节；
F4 Device_control 为 304 字节，任务配置 1024 字节。这不是运行时栈余量测量，
不包括未知调用路径和上下文开销；原版调用图未单独保留，不能据此量化栈增长。

## 必须实机确认

- F1 五片叶子的编号与 CAN ID 对应正确，F1/F4 单端替换和共同升级均能通信。
- 普通大小符、单/双目标、单点训练、灯光测试、传感器测试的操作与原版一致。
- 十环触发、连续击打、误击、超时、释放重入、塌陷和诊断结束后的行为一致。
- 计分与显示取整、组结束、复位及遥控离线/恢复一致。
- 电机启停、反向、大小符速度切换及曲线相位衔接一致。
- 长时间运行时检查 FreeRTOS 栈余量和任务运行时序。

上述硬件项目未在主机端代为确认。跨任务可变状态和默认任务计时方式仍沿用旧实现，
CAN DLC/接收错误验证、发送重试、时钟精度、注释提到的显示刷新问题均未混入此次重构。

## 回退

每个阶段单独提交，使用 `git log --oneline` 选择需要回退的原子提交。
回退应使用 `git revert <提交号>` 并重新编译验证；不要对含用户新修改的工作区
执行破坏性的整体重置。基线 `b02034c` 可用于完整比较和重新提取原版源码。
