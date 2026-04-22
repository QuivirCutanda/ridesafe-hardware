#ifndef SMS_MANAGER_H
#define SMS_MANAGER_H

#include <Arduino.h>

void initSMS();
bool sendSMS(String number, String message);

#endif