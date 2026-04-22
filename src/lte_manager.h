#pragma once

#include <Arduino.h>
#include <TinyGsmClient.h>

class LTEManager {
public:
    LTEManager();

    void begin();
    bool connect();
    bool isConnected();
    void disconnect();

    String getIP();
    int getSignalQuality();

    TinyGsmClient& getClient();
    TinyGsm& getModem();
    HardwareSerial& getATSerial();

private:
    bool startUart(uint32_t baud);
    bool waitForAT(uint32_t timeoutMs, uint8_t attempts);
    bool ensureModemResponsive();
    void logModemIdentity();
    void powerOnModem();

    HardwareSerial SerialAT;
    TinyGsm modem;
    TinyGsmClient client;
    uint32_t activeBaud;
};
