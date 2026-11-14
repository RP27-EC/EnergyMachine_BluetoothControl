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
#define MODE_SINGLE_SCORE ENERGY_MODE_SINGLE_SCORE
#define all_ring 0
#define most_ring 1
#define few_ring 2
void EnergyGame_Step(void);
void MotorControl_Step(void);
void RemoteCommand_UpdateMode(void);
void RemoteCommand_SelectSpeedMode(void);
void ScoreDisplay_Reset(void);
void ScoreDisplay_Step(float dt_s);
#endif
