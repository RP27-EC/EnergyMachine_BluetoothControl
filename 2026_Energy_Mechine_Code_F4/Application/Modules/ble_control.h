#ifndef F4_BLE_CONTROL_H
#define F4_BLE_CONTROL_H

#include <stdint.h>

void BleControl_Poll(void);
uint8_t BleControl_GameRunning(void);
void BleControl_Report(uint32_t now);

#endif
