# Device_control.c 流程图

```mermaid
%%{init: {'flowchart': {'nodeSpacing': 55, 'rankSpacing': 75, 'curve': 'linear'}, 'themeVariables': {'fontSize': '22px'}} }%%
flowchart TB
    A[任务启动 Device_control] --> B[初始化 PID 和随机序列]
    B --> C[进入 for 永久循环]
    C --> D[读取 tick 并计算 dt_s]
    D --> E[rc_sensor_heart_beat]

    E --> F{RC 是否离线}
    F -- 是 --> F1[停电机 清状态 清计时与显示缓存]
    F1 --> Z[osDelay 5ms]
    Z --> C

    F -- 否 --> G[更新板卡颜色与使能状态]

    subgraph MODE[模式控制流程]
        direction TB
        G --> H{当前是大符模式}
        H -- 是 --> H1{test_yes_3 是否为 0}
        H1 -- 是 --> H10[大符单激活流程]
        H1 -- 否 --> H11[大符双激活流程]
        H10 --> H12[更新击打组与总环统计]
        H11 --> H12

        H -- 否 --> I{当前是小符模式}
        I -- 是 --> I1[小符顺序激活与超时处理]
        I1 --> I2[命中或错打触发 Reset]
        I2 --> I3{Reset 是否触发}
        I3 -- 是 --> I4[重置灯臂状态与计数]
        I3 -- 否 --> I5[保持当前流程]
    end

    subgraph MOTOR[电机与遥控分支]
        direction TB
        H12 --> J[处理拨杆切换与随机参数]
        I4 --> J
        I5 --> J
        J --> K{电机开关状态}
        K -- 关 --> K1[CAN_cmd_motor 置零]
        K -- 开 --> K2[计算正弦目标转速并 PID 输出]
        K1 --> L[处理 SW1 SW2 CH 通道模式切换]
        K2 --> L
    end

    subgraph DISPLAY[数码显示流程]
        direction TB
        L --> M[更新大符或小符计时 Time]
        M --> N[扫描命中上升沿 更新 last_hit_ring_x10]
        N --> O[计算 time_running_now 与 hit_done_now]
        O --> P[计算 ring_to_show 总环数]
        P --> Q{显示阶段判断}
        Q -- 计时中 --> Q1[show_time 等于 Time]
        Q1 --> Q2[show_ring 等于 last_hit_ring_x10]
        Q -- 完成后 --> Q3[show_ring 等于 ring_to_show]
        Q2 --> R{show_time 或 show_ring 是否变化}
        Q3 --> R
        R -- 是 --> S[调用 WS_ShowNum_TimeRing 刷新]
        R -- 否 --> T[保持不刷屏]
        S --> U[更新 last_time 与 last_ring]
        T --> U
    end

    U --> Z

    classDef start fill:#1f6feb,color:#ffffff,stroke:#0b3d91,stroke-width:2px
    classDef action fill:#eaf2ff,color:#0a1f44,stroke:#7aa2ff,stroke-width:2px
    classDef decision fill:#fff4d6,color:#5c3b00,stroke:#e0b341,stroke-width:2px
    classDef endnode fill:#e6ffef,color:#0f5132,stroke:#4cbf7a,stroke-width:2px
    classDef stopnode fill:#ffe8e8,color:#7a1111,stroke:#f08a8a,stroke-width:2px

    class A start
    class F,H,H1,I,I3,K,Q,R decision
    class Z endnode
    class F1 stopnode
    class B,C,D,E,G,H10,H11,H12,I1,I2,I4,I5,J,K1,K2,L,M,N,O,P,Q1,Q2,Q3,S,T,U action
```

## 说明
- 风格与 `WS2812` 流程图保持一致：分区、配色、加大字号与间距。
- 该图为 `Device_control.c` 的主流程图，重点突出：模式流转、电机控制、命中显示与结算显示。
- 你当前需求“每次击打显示单次环数*10，完成后显示总环数”已在 `DISPLAY` 分区中体现。
