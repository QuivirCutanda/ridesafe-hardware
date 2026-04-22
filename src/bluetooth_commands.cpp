#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#include "bluetooth_commands.h"
#include "config.h"
#include "motor_commands.h"
#include "firebase_service.h"
#include "emergency_contacts.h"

BLEServer *pServer = nullptr;
BLECharacteristic *pCharacteristic = nullptr;


#define SERVICE_UUID "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-5678-1234-5678-abcdef123456"

extern bool parkUpdatePending;
extern bool parkUpdateValue;
extern String parkLat;
extern String parkLng;

bool deviceConnected = false;

class MyServerCallbacks : public BLEServerCallbacks
{
    void onConnect(BLEServer *pServer)
    {
        deviceConnected = true;
        Serial.println("BLE Client Connected");
    }

    void onDisconnect(BLEServer *pServer)
    {
        Serial.println("BLE Disconnected");

        delay(100); 
        pServer->getAdvertising()->start();

        Serial.println("Advertising restarted");
    }
};


bool parseBoolToken(String token, bool &valueOut)
{
    token.trim();
    token.toUpperCase();

    if (token == "1" || token == "TRUE" || token == "ON")
    {
        valueOut = true;
        return true;
    }

    if (token == "0" || token == "FALSE" || token == "OFF")
    {
        valueOut = false;
        return true;
    }

    return false;
}


bool parseCommand(const String &raw, String &keyOut, bool &valueOut)
{
    String cmd = raw;
    cmd.trim();

    if (cmd.length() == 0)
        return false;

    int sep = cmd.indexOf(':');
    if (sep < 0)
        sep = cmd.indexOf('=');
    if (sep < 0)
        sep = cmd.indexOf(' ');
    if (sep < 0)
        return false;

    String key = cmd.substring(0, sep);
    String valueToken = cmd.substring(sep + 1);

    key.trim();
    key.toUpperCase();

    if (!parseBoolToken(valueToken, valueOut))
        return false;

    if (key == "PARK")
    {
        keyOut = "PARK";
        return true;
    }
    if (key == "FIND")
    {
        keyOut = "FIND";
        return true;
    }
    if (key == "IGNITION")
    {
        keyOut = "IGNITION";
        return true;
    }
    if (key == "START")
    {
        keyOut = "START";
        return true;
    }

    return false;
}


void sendBLE(String msg)
{
    if (deviceConnected)
    {
        pCharacteristic->setValue(msg.c_str());
        pCharacteristic->notify();
    }
}


void sendStatus()
{
    String status =
        String("PARK=") + (getParkModeStatus() ? "1" : "0") +
        ";FIND=" + (getFindMotorCommand() ? "1" : "0") +
        ";IGNITION=" + (getIgnitionState() ? "1" : "0") +
        ";START=" + (getStarterState() ? "1" : "0");

    sendBLE(status);
}


void handleCommandLine(const String &line)
{
    String normalized = line;
    normalized.trim();
    normalized.toUpperCase();

    Serial.print(" CMD: ");
    Serial.println(normalized);

    if (normalized == "STATUS")
    {
        sendStatus();
        return;
    }

    if (normalized.startsWith("EC_"))
    {
        if (normalized.startsWith("EC_ADD:"))
        {
            String number = line.substring(line.indexOf(':') + 1);

            Serial.println("➡ EC_ADD");
            Serial.println(number);

            if (addEmergencyContact(number))
            {
                Serial.println("Contact added");
                sendBLE("OK:EC_ADD");
            }
            else
            {
                Serial.println("Add failed");
                sendBLE("ERR:EC_ADD");
            }

            return;
        }

        if (normalized.startsWith("EC_UPDATE:"))
        {
            String payload = line.substring(line.indexOf(':') + 1);

            int comma = payload.indexOf(',');
            if (comma == -1)
            {
                sendBLE("ERR:FORMAT");
                return;
            }

            int index = payload.substring(0, comma).toInt();
            String number = payload.substring(comma + 1);

            Serial.println("➡ EC_UPDATE");
            Serial.println(index);
            Serial.println(number);

            if (updateEmergencyContact(index, number))
                sendBLE("OK:EC_UPDATE");
            else
                sendBLE("ERR:EC_UPDATE");

            return;
        }

        if (normalized.startsWith("EC_DELETE:"))
        {
            int index = line.substring(line.indexOf(':') + 1).toInt();

            Serial.println("➡ EC_DELETE");
            Serial.println(index);

            if (deleteEmergencyContact(index))
                sendBLE("OK:EC_DELETE");
            else
                sendBLE("ERR:EC_DELETE");

            return;
        }

        if (normalized == "EC_GET")
        {
            String data = getAllEmergencyContacts();

            Serial.println("➡ EC_GET");
            Serial.println(data);

            sendBLE("EC_LIST:" + data);
            return;
        }

        sendBLE("ERR:UNKNOWN_EC_CMD");
        return;
    }

    String key;
    bool value = false;

    if (!parseCommand(line, key, value))
    {
        sendBLE("ERR:INVALID_CMD");
        return;
    }

    if (key == "PARK")
    {
        setParkMode(value);
        parkUpdatePending = true;
        parkUpdateValue = value;

        sendBLE(String("OK:PARK=") + (value ? "1" : "0"));
        return;
    }

    if (key == "FIND")
    {
        updateFindMotorStatus(value);
        sendBLE(String("OK:FIND=") + (value ? "1" : "0"));
        return;
    }

    if (key == "IGNITION")
    {
        setIgnition(value);
        sendBLE(String("OK:IGNITION=") + (value ? "1" : "0"));
        return;
    }

    if (key == "START")
    {
        if (triggerStarter(value))
            sendBLE(String("OK:START=") + (value ? "1" : "0"));
        else
            sendBLE("ERR:START_REJECTED");

        return;
    }
}

class MyCallbacks : public BLECharacteristicCallbacks
{
    void onWrite(BLECharacteristic *pCharacteristic)
    {
        std::string raw = pCharacteristic->getValue();

        if (raw.length() > 0)
        {
            String value = String(raw.c_str());

            Serial.print("Received: ");
            Serial.println(value);

            handleCommandLine(value);
        }
    }
};


void initBluetoothCommands()
{
    String deviceName = String("RideSafe-") + DEVICE_ID;

    BLEDevice::init(deviceName.c_str());

    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID);

    pCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY);

    pCharacteristic->setCallbacks(new MyCallbacks());
    pCharacteristic->addDescriptor(new BLE2902());

    pService->start();

    BLEAdvertising *advertising = BLEDevice::getAdvertising();
    advertising->addServiceUUID(SERVICE_UUID);
    advertising->setScanResponse(true);
    advertising->setMinPreferred(0x06);
    advertising->setMinPreferred(0x12);
    advertising->start();

    Serial.println("=================================");
    Serial.println("BLE Initialized!");
    Serial.print("Device Name: ");
    Serial.println(deviceName);
    Serial.println("=================================");
}

void loopBluetoothCommands()
{
}