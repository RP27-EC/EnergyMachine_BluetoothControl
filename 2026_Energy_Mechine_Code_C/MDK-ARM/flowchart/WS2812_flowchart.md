# WS2812 流程图

```mermaid
%%{init: {'flowchart': {'nodeSpacing': 55, 'rankSpacing': 75, 'curve': 'linear'}, 'themeVariables': {'fontSize': '22px'}} }%%
flowchart TB
    A[开始] --> B[调用 WS_ShowNum_TimeRing]

    subgraph MAIN[数字显示主流程]
        direction TB
        B --> C1[左侧显示 time 两位]
        B --> C2[右侧显示 ring 两位]
    end

    subgraph DRAW[每组两位的绘制流程]
        direction TB
        C1 --> D1[WS_ClearFrameRange 清空 36 像素并补复位]
        C2 --> D2[WS_ClearFrameRange 清空 36 像素并补复位]

        D1 --> E1{num 是否大于 99}
        D2 --> E2{num 是否大于 99}

        E1 -- 是 --> X1[保持空白并返回]
        E2 -- 是 --> X2[保持空白并返回]

        E1 -- 否 --> F1[计算十位和个位]
        E2 -- 否 --> F2[计算十位和个位]

        F1 --> G1[WS_ShowDigitAt 十位]
        F1 --> H1[WS_ShowDigitAt 个位]
        F2 --> G2[WS_ShowDigitAt 十位]
        F2 --> H2[WS_ShowDigitAt 个位]

        G1 --> I1[按掩码遍历七段]
        H1 --> I1
        G2 --> I2[按掩码遍历七段]
        H2 --> I2

        I1 --> J1[WS_SetSegment 定位像素]
        I2 --> J2[WS_SetSegment 定位像素]

        J1 --> K1[WS_EncodePixel 写入 24bit PWM]
        J2 --> K2[WS_EncodePixel 写入 24bit PWM]
    end

    subgraph DMA[发送与回调流程]
        direction TB
        K1 --> L[WS_Load_Ring]
        K2 --> L
        L --> M{ws3_busy 是否为 1}
        M -- 是 --> N[直接返回 防重入]
        M -- 否 --> O[启动 TIM3 CH3 DMA]
        O --> P[DMA 完成回调]
        P --> Q[停止 DMA 并清零比较值]
        Q --> R[ws3_busy 置 0]
        R --> S[结束]
    end

    classDef start fill:#1f6feb,color:#ffffff,stroke:#0b3d91,stroke-width:2px
    classDef action fill:#eaf2ff,color:#0a1f44,stroke:#7aa2ff,stroke-width:2px
    classDef decision fill:#fff4d6,color:#5c3b00,stroke:#e0b341,stroke-width:2px
    classDef endnode fill:#e6ffef,color:#0f5132,stroke:#4cbf7a,stroke-width:2px
    classDef stopnode fill:#ffe8e8,color:#7a1111,stroke:#f08a8a,stroke-width:2px

    class A start
    class E1,E2,M decision
    class S endnode
    class X1,X2,N stopnode
    class B,C1,C2,D1,D2,F1,F2,G1,G2,H1,H2,I1,I2,J1,J2,K1,K2,L,O,P,Q,R action
```

## 说明
- `WS_ClearFrameRange` 的目的：先把目标两位数字区域“打底清空”，再叠加本次要点亮的段，避免上一帧残留。
- 发送 DMA 不会自动清掉内存里的旧段数据，所以清空步骤是必要的。
