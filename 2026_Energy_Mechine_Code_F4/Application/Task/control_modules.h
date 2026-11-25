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
/* F4 控制任务共用依赖和模式常量。 */
#define MODE_SINGLE_SCORE ENERGY_MODE_SINGLE_SCORE
#define all_ring 0  // 不屏蔽环
#define most_ring 1 // 屏蔽 1～3 环
#define few_ring 2  // 屏蔽 1～6 环
#endif
