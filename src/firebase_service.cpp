#include <Arduino.h>

#include "firebase_service.h"
#include "config.h"
#include "lte_manager.h"
#include "park_service.h"


extern LTEManager lte;

const char FIREBASE_HOST[] = "ridesafe-6c372-default-rtdb.asia-southeast1.firebasedatabase.app";

bool firebaseReady = false;
static unsigned long lastFirebaseRetryMs = 0;
static bool httpInitialized = false;

namespace
{

    String readAtResponse(uint32_t timeoutMs)
    {
        HardwareSerial &at = lte.getATSerial();
        String resp = "";
        unsigned long start = millis();
        unsigned long lastByteMs = start;
        const uint32_t idleBreakMs = 300; 
        bool gotAny = false;

        while (millis() - start < timeoutMs)
        {
            while (at.available())
            {
                char c = at.read();
                resp += c;
                gotAny = true;
                lastByteMs = millis();
            }

            if (gotAny && (millis() - lastByteMs) > idleBreakMs)
            {
                break;
            }
            delay(2); 
        }

        return resp;
    }

    String sendAT(const String &cmd, uint32_t timeoutMs)
    {
        HardwareSerial &at = lte.getATSerial();

        while (at.available())
            at.read();

        at.print(cmd);
        at.print("\r\n");

        return readAtResponse(timeoutMs);
    }

    String sendATWaitToken(const String &cmd, const String &token, uint32_t timeoutMs)
    {
        HardwareSerial &at = lte.getATSerial();

        while (at.available())
            at.read();

        at.print(cmd);
        at.print("\r\n");

        String resp = "";
        unsigned long start = millis();

        while (millis() - start < timeoutMs)
        {
            while (at.available())
            {
                resp += (char)at.read();
            }

            if (resp.indexOf(token) != -1 || resp.indexOf("ERROR") != -1)
            {
                break;
            }

            delay(5);
        }

        return resp;
    }

    bool atOk(const String &cmd, uint32_t timeoutMs = 4000)
    {
        String r = sendAT(cmd, timeoutMs);
        bool ok = (r.indexOf("OK") != -1);

        if (!ok)
        {
            Serial.print("[FB][AT FAIL] ");
            Serial.println(cmd);
            Serial.println(r);
        }

        return ok;
    }

    bool parseHttpAction(const String &resp, int method, int &statusCode)
    {
        int p = resp.indexOf("+HTTPACTION:");
        if (p < 0)
            return false;

        int lineEnd = resp.indexOf('\n', p);
        if (lineEnd < 0)
            lineEnd = resp.length();

        String line = resp.substring(p, lineEnd);
        line.replace("\r", "");
        line.replace("+HTTPACTION:", "");
        line.trim();

        int firstComma = line.indexOf(',');
        int secondComma = line.indexOf(',', firstComma + 1);
        if (firstComma < 0 || secondComma < 0)
            return false;

        int parsedMethod = line.substring(0, firstComma).toInt();
        if (parsedMethod != method)
            return false;

        statusCode = line.substring(firstComma + 1, secondComma).toInt();
        return true;
    }

    bool httpPrepare(const String &url)
    {
        if (!httpInitialized)
        {
            Serial.println("[HTTP] First init...");

            if (!atOk("AT+HTTPINIT", 4000))
                return false;
            if (!atOk("AT+HTTPPARA=\"CID\",1", 2000))
                return false;

            atOk("AT+CSSLCFG=\"sslversion\",0,3", 3000);
            atOk("AT+CSSLCFG=\"authmode\",0,0", 3000);
            atOk("AT+CSSLCFG=\"ignorelocaltime\",0,1", 3000);
            atOk("AT+CSSLCFG=\"enableSNI\",0,1", 3000);

            httpInitialized = true;
        }

        if (!atOk("AT+HTTPPARA=\"URL\",\"" + url + "\"", 3000))
            return false;

        return true;
    }

    void resetHttp()
    {
        sendAT("AT+HTTPTERM", 2000);
        httpInitialized = false;
    }

    bool firebaseHttpPatch(const String &path, const String &payload, int &statusCode)
    {
        statusCode = -1;

        const String url = "https://" + String(FIREBASE_HOST) + "/" + path + ".json";

        if (!httpPrepare(url))
        {
            resetHttp();
            return false;
        }

        if (!atOk("AT+HTTPPARA=\"CONTENT\",\"application/json\"", 2000))
        {
            resetHttp();
            return false;
        }

        if (!atOk("AT+HTTPPARA=\"USERDATA\",\"X-HTTP-Method-Override: PATCH\"", 2000))
        {
            resetHttp();
            return false;
        }

        HardwareSerial &at = lte.getATSerial();
        while (at.available())
            at.read();

        at.print("AT+HTTPDATA=");
        at.print(payload.length());
        at.println(",5000");

        String prompt = readAtResponse(3000);
        if (prompt.indexOf("DOWNLOAD") == -1)
        {
            resetHttp();
            return false;
        }

        at.print(payload);

        String dataResp = readAtResponse(6000);
        if (dataResp.indexOf("OK") == -1)
        {
            resetHttp();
            return false;
        }

        String actionResp = sendATWaitToken("AT+HTTPACTION=1", "+HTTPACTION:", 10000);

        if (!parseHttpAction(actionResp, 1, statusCode))
        {
            Serial.println("[FB] HTTPACTION parse failed");
            Serial.println(actionResp);
            resetHttp();
            return false;
        }

        return true;
    }

    void firebasePATCH(const String &path, const String &payload)
    {
        int status = -1;

        bool ok = firebaseHttpPatch(path, payload, status);

        Serial.print("PATCH ");
        Serial.print(path);
        Serial.print(" -> ");
        Serial.println(ok ? status : -1);
    }

} 


void initFirebase()
{
    Serial.println("Initializing Firebase (FAST HTTP)...");

    if (!lte.isConnected())
    {
        Serial.println("LTE not connected");
        firebaseReady = false;
        return;
    }

    firebaseReady = true;
}

void loopFirebase()
{
    if (!firebaseReady)
    {
        if (lte.isConnected() && millis() - lastFirebaseRetryMs > 10000)
        {
            lastFirebaseRetryMs = millis();
            initFirebase();
        }
    }
}

String extractValue(const String &json, const String &key)
{
    int idx = json.indexOf("\"" + key + "\"");
    if (idx == -1)
        return "N/A";

    int colon = json.indexOf(":", idx);
    int comma = json.indexOf(",", colon);
    int end = json.indexOf("}", colon);

    if (comma == -1 || (end != -1 && end < comma))
    {
        comma = end;
    }

    String value = json.substring(colon + 1, comma);
    value.replace("\"", "");
    value.trim();

    return value;
}

String extractArray(const String &json, const String &key)
{
    int idx = json.indexOf("\"" + key + "\"");
    if (idx == -1)
        return "[]";

    int start = json.indexOf("{", idx);
    int end = json.indexOf("}", start);

    if (start == -1 || end == -1)
        return "[]";

    return json.substring(start, end + 1);
}

void firebaseGET(const String &path)
{
    if (!firebaseReady)
        return;

    int statusCode = -1;
    String url = "https://" + String(FIREBASE_HOST) + "/" + path + ".json";

    Serial.println("\n[GET] Fetching FULL DEVICE DATA...");
    Serial.println(url);

    unsigned long startTime = millis();

    if (!httpPrepare(url))
    {
        Serial.println("[GET] HTTP prepare failed");
        resetHttp();
        return;
    }

    if (!atOk("AT+HTTPPARA=\"CONTENT\",\"application/json\"", 2000))
    {
        Serial.println("[GET] Failed to set content type");
        resetHttp();
        return;
    }

    String actionResp = sendATWaitToken("AT+HTTPACTION=0", "+HTTPACTION:", 10000);

    if (!parseHttpAction(actionResp, 0, statusCode))
    {
        Serial.println("[GET] HTTPACTION parse failed");
        Serial.println(actionResp);
        resetHttp();
        return;
    }

    Serial.print("[GET] Status Code: ");
    Serial.println(statusCode);

    String raw = sendAT("AT+HTTPREAD", 10000);

    unsigned long endTime = millis();


    Serial.println("\n===== RAW JSON =====");
    Serial.println(raw);
    Serial.println("====================");

    Serial.println("\n===== PARSED DATA =====");

    Serial.println("[COMMANDS]");
    Serial.println("findMotor: " + extractValue(raw, "findMotor"));
    Serial.println("emergencyContact: " + extractArray(raw, "emergencyContact"));

    Serial.println("\n[LOCATION]");
    Serial.println("lat: " + extractValue(raw, "latitude"));
    Serial.println("lng: " + extractValue(raw, "longitude"));

    Serial.println("\n[TELEMETRY]");
    Serial.println("speed: " + extractValue(raw, "speed"));
    Serial.println("impactForce: " + extractValue(raw, "impactForce"));
    Serial.println("movementDistance: " + extractValue(raw, "movementDistance"));
    Serial.println("batteryLevel: " + extractValue(raw, "batteryLevel"));

    Serial.println("\n[STATUS]");
    Serial.println("isOnline: " + extractValue(raw, "isOnline"));
    Serial.println("accidentDetected: " + extractValue(raw, "accidentDetected"));
    Serial.println("theftDetected: " + extractValue(raw, "theftDetected"));

    Serial.println("\n[PARK]");
    Serial.println("active: " + extractValue(raw, "active"));

    Serial.println("\n[SETTINGS]");
    Serial.println("alertRadius: " + extractValue(raw, "alertRadius"));
    Serial.println("autoLockTimeout: " + extractValue(raw, "autoLockTimeout"));

    Serial.println("\n[META]");
    Serial.println("firmware: " + extractValue(raw, "firmwareVersion"));
    Serial.println("lastUpdate: " + extractValue(raw, "lastUpdate"));

    Serial.println("\n=========================");

    Serial.print("Response Time: ");
    Serial.print(endTime - startTime);
    Serial.println(" ms");
}


unsigned long long getUnixTimeMs()
{
    String resp = sendAT("AT+CCLK?", 2000);

    int firstQuote = resp.indexOf("\"");
    int secondQuote = resp.indexOf("\"", firstQuote + 1);

    if (firstQuote == -1 || secondQuote == -1) return millis(); // fallback

    String timeStr = resp.substring(firstQuote + 1, secondQuote);

    int year = timeStr.substring(0, 2).toInt() + 2000;
    int month = timeStr.substring(3, 5).toInt();
    int day = timeStr.substring(6, 8).toInt();
    int hour = timeStr.substring(9, 11).toInt();
    int minute = timeStr.substring(12, 14).toInt();
    int second = timeStr.substring(15, 17).toInt();

    struct tm t;
    t.tm_year = year - 1900;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min = minute;
    t.tm_sec = second;

    time_t epoch = mktime(&t);

    return (unsigned long long)epoch * 1000ULL;
}

void updateParkStatus(bool active, String lat, String lng)
{
    if (!lte.isConnected()) {
        Serial.println("LTE NOT CONNECTED");
        return;
    }

    if (!firebaseReady) {
        Serial.println("FIREBASE NOT READY");
        return;
    }

    String path = String(DEVICE_ID) + "/park";
    unsigned long long timestamp = getUnixTimeMs();

    String payload = "{";

    payload += "\"active\":" + String(active ? "true" : "false");

    if (active)
    {
        payload += ",\"activatedAt\":" + String(timestamp);

        payload += ",\"location\":{";
        payload += "\"latitude\":" + lat + ",";
        payload += "\"longitude\":" + lng;
        payload += "}";
    }

    payload += "}";

    Serial.println("SENDING PARK UPDATE...");
    Serial.println(payload);

    firebasePATCH(path, payload);
}



void sendLiveData(
    String latitude,
    String longitude,
    float speed,
    float impactForce,
    float movementDistance,
    float batteryLevel,
    bool isOnline,
    bool accidentDetected,
    bool theftDetected)
{
    if (!firebaseReady)
        return;

    String basePath = String(DEVICE_ID);
    unsigned long long timestamp = getUnixTimeMs();

    String payload = "{";

    payload += "\"location\":{";
    payload += "\"latitude\":" + latitude + ",";
    payload += "\"longitude\":" + longitude + "},";

    payload += "\"telemetry\":{";
    payload += "\"speed\":" + String(speed, 2) + ",";
    payload += "\"impactForce\":" + String(impactForce, 2) + ",";
    payload += "\"movementDistance\":" + String(movementDistance, 2) + ",";
    payload += "\"batteryLevel\":" + String(batteryLevel, 2);
    payload += "},";

    payload += "\"status\":{";
    payload += "\"isOnline\":" + String(isOnline ? "true" : "false") + ",";
    payload += "\"accidentDetected\":" + String(accidentDetected ? "true" : "false") + ",";
    payload += "\"theftDetected\":" + String(theftDetected ? "true" : "false");
    payload += "},"; 

    payload += "\"meta\":{";
    payload += "\"lastUpdate\":" + String(timestamp);
    payload += "}";

    payload += "}";

    firebasePATCH(basePath, payload);

    checkParkActivation(latitude, longitude);

    Serial.println("----- FIREBASE PAYLOAD -----");
    Serial.println(payload);
    Serial.println("----------------------------");
}