#include "lte_manager.h"
#include "config.h"
#include <cstring>

#define SerialMon Serial

LTEManager::LTEManager()
    : SerialAT(2), modem(SerialAT), client(modem), activeBaud(0)
{
}

bool LTEManager::startUart(uint32_t baud)
{
    SerialAT.end();
    delay(80);
    SerialAT.begin(baud, SERIAL_8N1, MODEM_RX_PIN, MODEM_TX_PIN);
    delay(250);
    activeBaud = baud;
    return true;
}

bool LTEManager::waitForAT(uint32_t timeoutMs, uint8_t attempts)
{
    for (uint8_t i = 0; i < attempts; ++i) {
        if (modem.testAT(timeoutMs)) {
            return true;
        }
        delay(150);
    }
    return false;
}

void LTEManager::powerOnModem()
{
    if (MODEM_PWRKEY_PIN < 0) {
        return;
    }

    pinMode(MODEM_PWRKEY_PIN, OUTPUT);

    SerialMon.println("[LTE] Pulsing PWRKEY (active LOW assumption)...");
    digitalWrite(MODEM_PWRKEY_PIN, HIGH);
    delay(100);
    digitalWrite(MODEM_PWRKEY_PIN, LOW);
    delay(1200);
    digitalWrite(MODEM_PWRKEY_PIN, HIGH);
    delay(5000);

    if (waitForAT(1200, 2)) {
        return;
    }

    SerialMon.println("[LTE] Pulsing PWRKEY (active HIGH fallback)...");
    digitalWrite(MODEM_PWRKEY_PIN, LOW);
    delay(100);
    digitalWrite(MODEM_PWRKEY_PIN, HIGH);
    delay(1200);
    digitalWrite(MODEM_PWRKEY_PIN, LOW);
    delay(5000);
}

bool LTEManager::ensureModemResponsive()
{
    if (waitForAT(1200, 2)) {
        return true;
    }

    if (MODEM_PWRKEY_PIN >= 0) {
        powerOnModem();
        if (waitForAT(1200, 3)) {
            return true;
        }
    }

    SerialMon.println("[LTE] AT failed at fixed baud 115200");
    return false;
}

void LTEManager::logModemIdentity()
{
    SerialMon.print("[LTE] Modem: ");
    SerialMon.println(modem.getModemName());

    const String info = modem.getModemInfo();
    if (info.length() > 0) {
        SerialMon.print("[LTE] Info: ");
        SerialMon.println(info);
    }

    SerialMon.print("[LTE] UART baud: ");
    SerialMon.println(activeBaud);
}

void LTEManager::begin()
{
    SerialMon.println("[LTE] Initializing...");
    SerialMon.print("[LTE] UART pins RX/TX: ");
    SerialMon.print(MODEM_RX_PIN);
    SerialMon.print("/");
    SerialMon.println(MODEM_TX_PIN);

    if (MODEM_DTR_PIN >= 0) {
        pinMode(MODEM_DTR_PIN, OUTPUT);
        digitalWrite(MODEM_DTR_PIN, LOW);
    }
    if (MODEM_RING_PIN >= 0) {
        pinMode(MODEM_RING_PIN, INPUT);
    }

    startUart(115200);

    if (!ensureModemResponsive()) {
        SerialMon.println("[LTE] Modem not responding on UART.");
        SerialMon.println("[LTE] Check modem power rail, GND, TX/RX crossing, and PWRKEY wiring.");
        return;
    }

    if (!modem.init()) {
        SerialMon.println("[LTE] Modem init failed, trying restart...");
        modem.restart();
    }

    logModemIdentity();

    modem.setNetworkMode(2);
}

bool LTEManager::connect()
{
    SerialMon.println("[LTE] Connecting to network...");

    if (!ensureModemResponsive()) {
        SerialMon.println("[LTE] AT unreachable during connect");
        return false;
    }

    SimStatus simStatus = SIM_ERROR;
    const unsigned long simWaitStart = millis();
    while (millis() - simWaitStart < 30000UL) {
        simStatus = modem.getSimStatus(3000L);
        if (simStatus == SIM_READY) {
            break;
        }
        delay(1000);
    }

    if (simStatus != SIM_READY) {
        SerialMon.print("[LTE] SIM not ready, status=");
        SerialMon.println((int)simStatus);
        SerialMon.println("[LTE] SIM_ERROR often means no SIM, bad SIM contact, PIN-locked SIM, or modem power issue.");
        return false;
    }

    const int signal = modem.getSignalQuality();
    SerialMon.print("[LTE] Signal quality (CSQ): ");
    SerialMon.println(signal);

    if (!modem.waitForNetwork(90000L, true))
    {
        SerialMon.println("[LTE] Network registration failed");
        return false;
    }

    SerialMon.print("[LTE] Operator: ");
    SerialMon.println(modem.getOperator());

    if (modem.isGprsConnected()) {
        SerialMon.println("[LTE] GPRS already connected");
        return true;
    }

    const char *apnCandidates[] = {
        APN,
        "internet.dito.ph",
        "internet",
        "smartlte",
        "internet.globe.com.ph"
    };

    const int apnCount = sizeof(apnCandidates) / sizeof(apnCandidates[0]);
    for (int i = 0; i < apnCount; ++i) {
        const char *apn = apnCandidates[i];
        if (strlen(apn) == 0) {
            continue;
        }

        bool alreadyTried = false;
        for (int j = 0; j < i; ++j) {
            if (strcmp(apn, apnCandidates[j]) == 0) {
                alreadyTried = true;
                break;
            }
        }
        if (alreadyTried) {
            continue;
        }

        SerialMon.print("[LTE] Trying APN: ");
        SerialMon.println(apn);

        if (modem.gprsConnect(apn, GPRS_USER, GPRS_PASS)) {
            SerialMon.println("[LTE] Connected!");
            SerialMon.print("[LTE] IP: ");
            SerialMon.println(getIP());
            return true;
        }

        SerialMon.println("[LTE] APN failed");
        modem.gprsDisconnect();
        delay(1500);
    }

    SerialMon.println("[LTE] All APN attempts failed");
    return false;
}

bool LTEManager::isConnected()
{
    return modem.isNetworkConnected() && modem.isGprsConnected();
}

void LTEManager::disconnect()
{
    modem.gprsDisconnect();
    SerialMon.println("[LTE] Disconnected");
}

String LTEManager::getIP()
{
    IPAddress ip = modem.localIP();
    return ip.toString();
}

int LTEManager::getSignalQuality()
{
    return modem.getSignalQuality();
}

TinyGsmClient &LTEManager::getClient()
{
    return client;
}

TinyGsm &LTEManager::getModem()
{
    return modem;
}

HardwareSerial &LTEManager::getATSerial()
{
    return SerialAT;
}
