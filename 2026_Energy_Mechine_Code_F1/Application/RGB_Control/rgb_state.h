#ifndef ENERGY_RGB_STATE_H
#define ENERGY_RGB_STATE_H
#include "RGB_Control.h"
/* Internal F1 module interface. Wire objects remain owned by CAN. */
extern Rings_Key_t Rings_Key;
extern Rings_Key_record_t Rings_Key_record;
extern Dafu_color_set_t Dafu_color_set;
extern uint8_t Device_mode;
extern uint8_t pressure;
void TargetSensor_Update(void);
void DAFU_SingleScore_Control(void);
#endif
