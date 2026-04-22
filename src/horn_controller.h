#ifndef HORN_CONTROLLER_H
#define HORN_CONTROLLER_H

#include <Arduino.h>

void initHorn();
void setHorn(bool enabled, unsigned long durationMs = 0);

#endif
