#ifndef EMERGENCY_CONTACTS_H
#define EMERGENCY_CONTACTS_H

#include <Arduino.h>

#define MAX_CONTACTS 10

extern String emergencyContacts[MAX_CONTACTS];
extern int emergencyContactCount;

void fetchEmergencyContacts();

int getEmergencyContactCount();
String getEmergencyContact(int index);

bool addEmergencyContact(String number);
bool updateEmergencyContact(int index, String number);
bool deleteEmergencyContact(int index);
String getAllEmergencyContacts();

#endif