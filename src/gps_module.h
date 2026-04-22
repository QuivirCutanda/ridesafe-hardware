#ifndef GPS_MODULE_H
#define GPS_MODULE_H

#include <Arduino.h>

void initGPS();
void updateGPS();

String getLatitude();
String getLongitude();
double getSpeedKmph();
bool isGPSValid();

#endif