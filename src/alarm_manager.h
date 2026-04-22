#ifndef ALARM_MANAGER_H
#define ALARM_MANAGER_H

#include <Arduino.h>

void initAlarmManager();
void updateAlarm(bool theftTrigger,  bool findMotor);

#endif