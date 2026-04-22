#ifndef PARK_SERVICE_H
#define PARK_SERVICE_H

#include <Arduino.h>

extern bool parkModeActive;
extern uint64_t lastActivatedAt;

void updateParkMode(bool state);
void checkParkActivation(String latitude, String longitude);

void saveParkLocation(double lat, double lng);
bool getSavedParkLocation(double &lat, double &lng);

#endif
