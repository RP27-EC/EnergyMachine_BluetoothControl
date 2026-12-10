#include "rp_math.h"

int numbers[] = {0, 1, 2, 3, 4};

// 自定义伪随机数生成器（比 rand() 更高效）
static uint32_t prng_seed = 12345; // 初始种子可修改

//线性同余生成器（LCG）
uint32_t custom_rand()
{
    //新种子 = (旧种子 × A + C) mod 2³¹
    prng_seed = (prng_seed * 1103515245 + 12345) & 0x7FFFFFFF;
    return prng_seed;
}

void Random_Number_Generate()
{

    int n = 5; // 数组长度

    // 用系统滴答计时器初始化种子（提高随机性），用于第一次进去LCG的旧值可以进行新计算（计算起点）
    prng_seed = HAL_GetTick(); // 如果没有 HAL，用其他计时器或固定值

    // Fisher-Yates 洗牌算法
    for (int i = n - 1; i > 0; i--)
    {
        uint32_t rand_num = custom_rand();
        int j = rand_num % (i + 1); // 生成 0~i 的随机索引
        // 交换 numbers[i] 和 numbers[j]
        int temp = numbers[i];
        numbers[i] = numbers[j];
        numbers[j] = temp;
    }
}

int16_t RampInt(int16_t final, int16_t now, int16_t ramp)
{
    int32_t buffer = 0;

    buffer = final - now;
    if (buffer > 0)
    {
        if (buffer > ramp)
            now += ramp;
        else
            now += buffer;
    }
    else
    {
        if (buffer < -ramp)
            now += -ramp;
        else
            now += buffer;
    }

    return now;
}

float RampFloat(float final, float now, float ramp)
{
    float buffer = 0;

    buffer = final - now;
    if (buffer > 0)
    {
        if (buffer > ramp)
            now += ramp;
        else
            now += buffer;
    }
    else
    {
        if (buffer < -ramp)
            now += -ramp;
        else
            now += buffer;
    }

    return now;
}
/*
    死区
*/
float DeathZoom(float input, float center, float death)
{
    if (abs(input - center) < death)
        return center;
    return input;
}
