#ifndef CONFIG_H
#define CONFIG_H



// ================= DEVICE ID =================
#define DEVICE_ID "RS-000002"
#define FW_VERSION "debug-fb-2026-04-10-rtdb-snapshot-v2"

// ================= RELAY =================
#define RELAY_PIN 23

// ============================
// RELAY CONTROL
// ============================
#define IGNITION_RELAY_PIN 13
#define STARTER_RELAY_PIN 19   

// ================= STATUS =================
#define DEVICE_READY 18


// ================= BATTERY =================
#define BATTERY_PIN 34


// ================= SIM-7600G =================
#define MODEM_RX_PIN      26
#define MODEM_TX_PIN      27
#define MODEM_PWRKEY_PIN  -1   // set -1 for 4-wire setup (VCC/GND/TX/RX only)
#define MODEM_DTR_PIN     -1
#define MODEM_RING_PIN    -1

#define MODEM_BAUD        115200

// APN (change based on your SIM)
// #define APN               "internet" //TNT
//#define APN "internet.globe.com.ph" //TM
//#define APN "smartlte" //Smart
//#define APN "internet.globe.com.ph" //Globe Prepaid

#define APN               "internet.dito.ph" //DITO
#define GPRS_USER         ""
#define GPRS_PASS         ""


// ================= GPIO =================
#define LED_PIN 4
#define SDA_PIN 21
#define SCL_PIN 22
#define MPU_ADDR 0x68


// ================= NEO-M8N =================
#define GPS_RX_PIN 16  
#define GPS_TX_PIN 17   
#define GPS_BAUD_RATE 9600
#define MIN_SATELLITES 4
#define MAX_HDOP 2.5
#define GPS_FIX_TIMEOUT 5000
#define SPEED_THRESHOLD_KMPH 1.0
#define MOVEMENT_THRESHOLD 2.0   // km/h (consider moving if above this)





// ================= MPU =================
#define MPU_LED_PIN 25
#define CENTER_TOLERANCE 15
#define DEG_THRESHOLD 70

// ================= WiFi =================
#define WIFI_SSID "CONNECT"
#define WIFI_PASSWORD "nopass1234"

// ================= Firebase =================
#define API_KEY "AIzaSyB42ylQdfPz2rJNcQJtOYIZFLrBNHFeoJs"
#define DATABASE_URL "https://ridesafe-6c372-default-rtdb.asia-southeast1.firebasedatabase.app/"

// IMPORTANT: Enable Email/Password auth in Firebase Console
#define USER_EMAIL "ridesafehardware.v2@gmail.com"
#define USER_PASSWORD "ridesafehardware.v22003#asfhuEBwei"

#endif
