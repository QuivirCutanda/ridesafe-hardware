#include <Arduino.h>
#include "config.h"
#include "battery_monitor.h"

#define ADC_MAX 4095.0
#define REF_VOLTAGE 3.3
#define VOLTAGE_DIVIDER_RATIO 5.0  

void initBattery()
{
    pinMode(BATTERY_PIN, INPUT);
}

float getBatteryVoltage()
{
    int adcValue = analogRead(BATTERY_PIN);

    float voltage = (adcValue / ADC_MAX) * REF_VOLTAGE;
    voltage *= VOLTAGE_DIVIDER_RATIO;

    return voltage;
}

float getBatteryPercentage()
{
    float voltage = getBatteryVoltage();

    float percent = (voltage - 11.0) * 100.0 / (12.6 - 11.0);

    if (percent > 100) percent = 100;
    if (percent < 0) percent = 0;

    return percent;
}
