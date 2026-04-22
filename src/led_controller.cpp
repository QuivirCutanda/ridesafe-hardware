#include <Arduino.h>
#include "config.h"
#include "led_controller.h"

void initLED()
{
    pinMode(MPU_LED_PIN, OUTPUT);
    digitalWrite(MPU_LED_PIN, LOW);
}

void updateLED(bool notCentered, bool accident) { digitalWrite(MPU_LED_PIN, (notCentered || accident) ? HIGH : LOW); }
