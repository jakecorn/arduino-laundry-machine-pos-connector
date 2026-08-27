#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

void setupSensor();
void handleSpinSensor();

// Returns true if wash LED/light is still seen during boot observe window.
bool observeWashLightOnBoot();

extern bool spinActive;
extern bool spinStatusChanged;

#endif