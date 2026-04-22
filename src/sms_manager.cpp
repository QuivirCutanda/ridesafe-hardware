#include <Arduino.h>
#include "sms_manager.h"
#include "lte_manager.h"

extern LTEManager lte;

void initSMS()
{
    Serial.println("Initializing SMS service (shared LTE modem)...");

    if (!lte.getModem().testAT(2000)) {
        Serial.println("SMS modem check failed");
        return;
    }

    Serial.println("SMS modem ready");
}

bool sendSMS(String number, String message)
{
    if (!lte.isConnected()) {
        Serial.println("SMS: LTE not connected, trying reconnect...");
        if (!lte.connect()) {
            Serial.println("SMS FAILED (no LTE)");
            return false;
        }
    }

    Serial.print("Sending SMS to: ");
    Serial.println(number);

    if (lte.getModem().sendSMS(number, message)) {
        Serial.println("SMS SENT SUCCESS");
        return true;
    }

    Serial.println("SMS FAILED");
    return false;
}
