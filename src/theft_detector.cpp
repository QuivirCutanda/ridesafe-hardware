#include "theft_detector.h"
#include "park_service.h"
#include "motor_commands.h"

static const float ALERT_RADIUS_METERS = 10.0f;

static double parkLat = 0.0;
static double parkLng = 0.0;

static bool theftDetected = false;
static float movementDistance = 0.0;

static bool theftTimerStarted = false;
static unsigned long theftStartTime = 0;
static const unsigned long IGNITION_CUTOFF_DELAY = 300000; 

static double calculateDistanceMeters(double lat1, double lon1, double lat2, double lon2)
{
    const double R = 6371000;

    double dLat = radians(lat2 - lat1);
    double dLon = radians(lon2 - lon1);

    double a =
        sin(dLat / 2) * sin(dLat / 2) +
        cos(radians(lat1)) * cos(radians(lat2)) *
            sin(dLon / 2) * sin(dLon / 2);

    double c = 2 * atan2(sqrt(a), sqrt(1 - a));

    return R * c;
}

void initTheftDetector()
{
    Serial.println("Theft detector init start");

    theftDetected = false;
    movementDistance = 0;

    theftTimerStarted = false;
    theftStartTime = 0;

    Serial.println("Theft detector ready");
}

void updateTheftDetector(bool parkMode, String lat, String lng, bool gpsValid)
{
    Serial.println("----- THEFT DETECTOR CHECK -----");

    if (!parkMode)
    {
        theftDetected = false;
        movementDistance = 0;

        theftTimerStarted = false;
        theftStartTime = 0;

        Serial.println("Park mode disabled");
        return;
    }

    double savedLat = 0;
    double savedLng = 0;
    if (!getSavedParkLocation(savedLat, savedLng))
    {
        Serial.println("Failed to load park location");
        return;
    }

    parkLat = savedLat;
    parkLng = savedLng;

    if (!gpsValid)
    {
        Serial.println("Waiting for GPS fix...");
        return;
    }

    double currentLat = lat.toDouble();
    double currentLng = lng.toDouble();

    movementDistance = calculateDistanceMeters(
        parkLat,
        parkLng,
        currentLat,
        currentLng);

    Serial.print("Distance From Park: ");
    Serial.println(movementDistance);

    if (movementDistance > ALERT_RADIUS_METERS)
    {
        if (!theftDetected)
        {
            Serial.println("THEFT DETECTED!");
        }

        theftDetected = true;

        if (!theftTimerStarted)
        {
            theftTimerStarted = true;
            theftStartTime = millis();

            Serial.println("Theft timer started (5 min countdown)");
        }

        if (theftTimerStarted &&
            millis() - theftStartTime >= IGNITION_CUTOFF_DELAY)
        {
            if (getIgnitionState())
            {
                Serial.println("5 MIN PASSED → TURNING OFF IGNITION!");
                setIgnition(false);
            }
        }
    }
    else
    {
        theftDetected = false;

        theftTimerStarted = false;
        theftStartTime = 0;

        Serial.println("Vehicle inside safe radius");
    }

    Serial.println("--------------------------------");
}

bool isTheftDetected()
{
    return theftDetected;
}

float getMovementDistance()
{
    return movementDistance;
}