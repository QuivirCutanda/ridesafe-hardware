#include "park_service.h"

#include <cstdlib>

bool parkModeActive = false;
uint64_t lastActivatedAt = 0;

static bool savedParkLocationLoaded = false;
static bool locationSavedForCurrentActivation = false;
static double savedParkLat = 0.0;
static double savedParkLng = 0.0;

void updateParkMode(bool state)
{
    parkModeActive = state;

    if (!parkModeActive) {
        locationSavedForCurrentActivation = false;
    }

    if (state)
        Serial.println("Park mode ON");
    else
        Serial.println("Park mode OFF");
}

void saveParkLocation(double lat, double lng)
{
    savedParkLat = lat;
    savedParkLng = lng;
    savedParkLocationLoaded = true;
}

bool getSavedParkLocation(double &lat, double &lng)
{
    if (!savedParkLocationLoaded)
    {
        return false;
    }

    lat = savedParkLat;
    lng = savedParkLng;

    return true;
}

void checkParkActivation(String latitude, String longitude)
{
    if (!parkModeActive)
    {
        locationSavedForCurrentActivation = false;
        return;
    }

    if (locationSavedForCurrentActivation)
    {
        return;
    }

    if (latitude == "0.0")
    {
        return;
    }

    const double lat = latitude.toDouble();
    const double lng = longitude.toDouble();

    saveParkLocation(lat, lng);
    locationSavedForCurrentActivation = true;

    Serial.println("Park location saved (local activation)");
}
