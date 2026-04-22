#ifndef MOTOR_COMMANDS_H
#define MOTOR_COMMANDS_H

#include <Arduino.h>

extern bool parkModeStatus;


bool getParkModeStatus();
void setParkMode(bool value);
void updateParkModeStatus(bool value);
bool getFindMotorCommand();
void updateFindMotorStatus(bool value);

void initMotorControl();
void setIgnition(bool state);
bool getIgnitionState();
bool triggerStarter(bool state);
bool getStarterState();
void loopMotorControl();
#endif
