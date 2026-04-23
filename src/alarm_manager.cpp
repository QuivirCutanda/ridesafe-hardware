#include <Arduino.h>
#include "alarm_manager.h"
#include "horn_controller.h"
#include "motor_commands.h"

static bool alarmWindowActive = false;
static bool cooldownActive = false;
static bool hornState = false;

static unsigned long alarmWindowStart = 0;
static unsigned long phaseStart = 0;
static unsigned long cooldownStart = 0;

static bool systemReady = false;

const unsigned long TOTAL_ALARM_WINDOW = 180000;  // 3 minutes
const unsigned long HORN_ON_TIME = 25000;         // 25 sec
const unsigned long HORN_OFF_TIME = 5000;         // 5 sec
const unsigned long COOLDOWN_TIME = 120000;       // 2 minutes

void initAlarmManager()
{
    initHorn();
    setHorn(false);

    alarmWindowActive = false;
    cooldownActive = false;
    hornState = false;
    systemReady = false;

    Serial.println("Alarm Manager Ready");
}

void updateAlarm(bool theftOrAccident, bool findMotor)
{
    unsigned long now = millis();


    if (findMotor)
    {
        setHorn(true);
        return; 
    }

    if (!alarmWindowActive)
        setHorn(false);


    if (theftOrAccident && !alarmWindowActive && !cooldownActive)
    {
        alarmWindowActive = true;
        alarmWindowStart = now;
        phaseStart = now;
        hornState = true;

        setHorn(true);
        Serial.println("Timed Alarm Started");
    }


    if (alarmWindowActive)
    {
        if (now - alarmWindowStart >= TOTAL_ALARM_WINDOW)
        {
            alarmWindowActive = false;
            cooldownActive = true;
            cooldownStart = now;

            hornState = false;
            setHorn(false);
            setIgnition(false);
            Serial.println("Alarm Ended → Cooldown");
            return;
        }

        if (hornState && now - phaseStart >= HORN_ON_TIME)
        {
            hornState = false;
            phaseStart = now;
            setHorn(false);
        }
        else if (!hornState && now - phaseStart >= HORN_OFF_TIME)
        {
            hornState = true;
            phaseStart = now;
            setHorn(true);
        }
    }


    if (cooldownActive)
    {
        if (now - cooldownStart >= COOLDOWN_TIME)
        {
            cooldownActive = false;
            Serial.println("Cooldown Finished");
        }
    }
}