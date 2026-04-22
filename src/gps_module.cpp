#include <Arduino.h>
#include <TinyGPS++.h>
#include "gps_module.h"
#include "config.h"

HardwareSerial GPS(1);
TinyGPSPlus gps;


static String latitude  = "0.000000";
static String longitude = "0.000000";
static double speedKmph = 0.0;

static bool validFix = false;
static unsigned long lastFixTime  = 0;
static unsigned long lastDataTime = 0;

static bool gpsDisconnectedPrinted = false;
static bool gpsWaitingPrinted = false;

void initGPS()
{
    GPS.begin(GPS_BAUD_RATE, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
    delay(1000);

    lastDataTime = millis();
    lastFixTime  = millis();

    Serial.println("================================");
    Serial.println("GPS Initialized (UART1)");
    Serial.println("================================");
}

void updateGPS()
{
    while (GPS.available())
    {
        char c = GPS.read();

        // DEBUG RAW GPS (uncomment if needed)
        Serial.write(c);

        gps.encode(c);
        lastDataTime = millis();
    }

    if (millis() - lastDataTime > 3000)
    {
        validFix = false;

        if (!gpsDisconnectedPrinted)
        {
            Serial.println("GPS Not Connected");
            gpsDisconnectedPrinted = true;
        }

        return;
    }
    else
    {
        gpsDisconnectedPrinted = false;
    }
    if (gps.location.isValid())
    {
        latitude  = String(gps.location.lat(), 6);
        longitude = String(gps.location.lng(), 6);

        double rawSpeed = gps.speed.kmph();
        speedKmph = (rawSpeed < SPEED_THRESHOLD_KMPH) ? 0.0 : rawSpeed;

        validFix = true;
        lastFixTime = millis();

        gpsWaitingPrinted = false;

        Serial.println("------------ GPS STATUS ------------");

        Serial.print("Satellites: ");
        Serial.println(gps.satellites.value());

        Serial.print("HDOP: ");
        Serial.println(gps.hdop.isValid() ? gps.hdop.hdop() : 99.99);

        Serial.print("Latitude: ");
        Serial.println(latitude);

        Serial.print("Longitude: ");
        Serial.println(longitude);

        Serial.print("Speed (km/h): ");
        Serial.println(speedKmph);


        if (gps.hdop.isValid())
        {
            float hdop = gps.hdop.hdop();

            if (hdop <= 1.5)
                Serial.println("EXCELLENT FIX");
            else if (hdop <= 2.5)
                Serial.println("GOOD FIX");
            else if (hdop <= 4.0)
                Serial.println("ACCEPTABLE FIX");
            else
                Serial.println("LOW QUALITY FIX");
        }
        else
        {
            Serial.println("HDOP Not Available");
        }

        Serial.println("------------------------------------\n");
    }
    else
    {
        if (millis() - lastFixTime > GPS_FIX_TIMEOUT)
        {
            validFix = false;

            if (!gpsWaitingPrinted)
            {
                Serial.println("Waiting for valid GPS fix...");
                gpsWaitingPrinted = true;
            }
        }
    }
}


String getLatitude()  { return latitude; }
String getLongitude() { return longitude; }
double getSpeedKmph() { return speedKmph; }
bool isGPSValid()     { return validFix; }