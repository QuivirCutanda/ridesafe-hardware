#ifndef FIREBASE_SERVICE_H
#define FIREBASE_SERVICE_H

#include <Arduino.h>

extern bool firebaseReady;

void initFirebase();
void loopFirebase();
void updateParkStatus(bool active, String lat, String lng);
void firebaseGET(const String &path);
void sendLiveData(
    String latitude,
    String longitude,
    float speed,
    float impactForce,
    float movementDistance,
    float batteryLevel,
    bool isOnline,
    bool accidentDetected,
    bool theftDetected);

#endif
