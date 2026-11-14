#ifndef ENERGY_CONTROL_MODULES_H
#define ENERGY_CONTROL_MODULES_H
#include "Device_control.h"
#include "control_state.h"
#include "rc.h"
#include "Motor.h"
#include "Flag_State.h"
#include "WS2812.h"
#include "rp_math.h"
#include "rp_config.h"
#include <math.h>
/* Task 内部操作接口；调用次序由 Device_control 保持。 */
#define MODE_SINGLE_SCORE ENERGY_MODE_SINGLE_SCORE
#define all_ring 0  // 不屏蔽环
#define most_ring 1 // 屏蔽 1～3 环
#define few_ring 2  // 屏蔽 1～6 环
void EnergyGame_Step(void);
void MotorControl_Step(void);
void RemoteCommand_UpdateMode(void);
void RemoteCommand_SelectSpeedMode(void);
void ScoreDisplay_Reset(void);
void ScoreDisplay_Step(float dt_s);
#endif
