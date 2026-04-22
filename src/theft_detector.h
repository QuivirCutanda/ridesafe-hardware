#ifndef THEFT_DETECTOR_H
#define THEFT_DETECTOR_H

#include <Arduino.h>

void initTheftDetector();
void updateTheftDetector(bool parkMode, String lat, String lng, bool gpsValid);

bool isTheftDetected();
float getMovementDistance();

#endif