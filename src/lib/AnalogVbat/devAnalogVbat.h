#pragma once

#if defined(TARGET_RX)

#include "common.h"
#include "device.h"

void Vbat_enableSlowUpdate(bool enable);
void Vbat_setCalibrationActive(bool active);

// Returns the calibrated pack voltage, or zero when no reading is available.
uint32_t Vbat_getMillivolts();

extern device_t AnalogVbat_device;

#endif
