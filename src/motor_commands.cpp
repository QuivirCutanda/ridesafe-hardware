#include <Arduino.h>

#include "motor_commands.h"
#include "park_service.h"
#include "config.h"
#include "gps_module.h"

bool parkModeStatus = false;
static bool findMotorStatus = false;
static bool ignitionState = false;
static bool starterActive = false;
static unsigned long starterStartTime = 0;
static const unsigned long STARTER_MAX_HOLD_MS = 3000;

static void releaseStarter(const char *reason = nullptr)
{
    digitalWrite(STARTER_RELAY_PIN, HIGH); 

    starterActive = false;
    starterStartTime = 0;

    if (reason != nullptr)
    {
        Serial.print("Starter released: ");
        Serial.println(reason);
    }
}


void updateParkModeStatus(bool value)
{
    parkModeStatus = value;

    Serial.print("ParkMode updated (local): ");
    Serial.println(parkModeStatus);
}

bool getParkModeStatus()
{
    return parkModeStatus;
}

void setParkMode(bool value)
{
    parkModeStatus = value;
    updateParkMode(value);

    Serial.print("ParkMode set (local): ");
    Serial.println(value);
}


bool getFindMotorCommand()
{
    return findMotorStatus;
}

void updateFindMotorStatus(bool value)
{
    findMotorStatus = value;

    Serial.print("FindMotor updated (local): ");
    Serial.println(findMotorStatus);
}


void initMotorControl()
{
    pinMode(IGNITION_RELAY_PIN, OUTPUT);
    pinMode(STARTER_RELAY_PIN, OUTPUT);

    digitalWrite(IGNITION_RELAY_PIN, LOW);
    digitalWrite(STARTER_RELAY_PIN, LOW);

    ignitionState = false;
    starterActive = false;
    starterStartTime = 0;

    Serial.println("Motor control initialized");
}


void setIgnition(bool state)
{
    ignitionState = state;

    digitalWrite(IGNITION_RELAY_PIN, state ? HIGH : LOW);

    if (!state)
    {
        releaseStarter("IGNITION_OFF");
    }

    Serial.print("Ignition: ");
    Serial.println(state ? "ON" : "OFF");
}

bool getIgnitionState()
{
    return ignitionState;
}

bool getStarterState()
{
    return starterActive;
}

bool triggerStarter(bool state)
{
    if (!state)
    {
        releaseStarter("MANUAL_OFF");
        Serial.println("Starter: RELEASED");
        return true;
    }

    if (getSpeedKmph() > 0)
    {
        Serial.println("Cannot start while moving!");
        releaseStarter("MOVING");
        return false;
    }

    if (!ignitionState)
    {
        Serial.println("Cannot start: Ignition OFF");
        releaseStarter("IGNITION_OFF");
        return false;
    }

    if (!starterActive)
    {
        starterActive = true;
        starterStartTime = millis();
        digitalWrite(STARTER_RELAY_PIN, LOW); 
        Serial.println("Starter: HOLDING (NC mode)");
    }

    return true;
}


void loopMotorControl()
{
    if (!starterActive)
    {
        return;
    }

    if (millis() - starterStartTime >= STARTER_MAX_HOLD_MS)
    {
        releaseStarter("TIMEOUT");
    }
}