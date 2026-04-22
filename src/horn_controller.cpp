#include "horn_controller.h"
#include "config.h"

static bool activeLow = true;

void initHorn()
{
    pinMode(RELAY_PIN, OUTPUT);
    setHorn(false, 0); 
}

void setHorn(bool enabled, unsigned long durationMs)
{
    if (activeLow)
        digitalWrite(RELAY_PIN, enabled ? LOW : HIGH);
    else
        digitalWrite(RELAY_PIN, enabled ? HIGH : LOW);

    if (enabled && durationMs > 0)
    {
        delay(durationMs);

        if (activeLow)
            digitalWrite(RELAY_PIN, HIGH);
        else
            digitalWrite(RELAY_PIN, LOW);
    }
}