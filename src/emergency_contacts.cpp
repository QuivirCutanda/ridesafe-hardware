#include "emergency_contacts.h"

String emergencyContacts[MAX_CONTACTS];
int emergencyContactCount = 0;

void fetchEmergencyContacts()
{
    emergencyContactCount = 0;
}


int getEmergencyContactCount()
{
    return emergencyContactCount;
}

String getEmergencyContact(int index)
{
    if (index < 0 || index >= emergencyContactCount)
        return "";

    return emergencyContacts[index];
}

bool addEmergencyContact(String number)
{
    number.trim();

    if (number.length() == 0)
        return false;

    if (emergencyContactCount >= MAX_CONTACTS)
        return false;

    emergencyContacts[emergencyContactCount++] = number;
    return true;
}

bool updateEmergencyContact(int index, String number)
{
    number.trim();

    if (index < 0 || index >= emergencyContactCount)
        return false;

    emergencyContacts[index] = number;
    return true;
}

bool deleteEmergencyContact(int index)
{
    if (index < 0 || index >= emergencyContactCount)
        return false;

    for (int i = index; i < emergencyContactCount - 1; i++)
    {
        emergencyContacts[i] = emergencyContacts[i + 1];
    }

    emergencyContactCount--;
    return true;
}

String getAllEmergencyContacts()
{
    String result = "";

    for (int i = 0; i < emergencyContactCount; i++)
    {
        result += String(i) + ":" + emergencyContacts[i];

        if (i < emergencyContactCount - 1)
            result += ",";
    }

    return result;
}