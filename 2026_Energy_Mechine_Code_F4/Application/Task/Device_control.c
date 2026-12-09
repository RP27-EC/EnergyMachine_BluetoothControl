#include "Device_control.h"
#include "Motor.h"
#include "ble_control.h"
#include "energy_game.h"
#include "motor_control.h"
#include "rp_math.h"
#include "score_display.h"

float usTms;
float cnt_ms;
int ring_mode;

void Device_control(void const *argument)
{
    (void)argument;
    MotorSpeedControl_Init();
    Random_Number_Generate();
    uint32_t last_time_tick = HAL_GetTick();

    for (;;)
    {
        uint32_t now_time_tick = HAL_GetTick();
        float dt_s = (now_time_tick - last_time_tick) / 1000.0f;
        last_time_tick = now_time_tick;

        BleControl_Poll();
        if (BleControl_GameRunning())
            EnergyGame_Step();

        MotorControl_Step();
        if (BleControl_GameRunning())
            ScoreDisplay_Step(dt_s);

        BleControl_Report(now_time_tick);
        osDelay(5);
    }
}
