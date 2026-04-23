  #include <Arduino.h>
  #include <Wire.h>

  #include "config.h"
  #include "mpu6050.h"
  #include "firebase_service.h"
  #include "led_controller.h"
  #include "battery_monitor.h"
  #include "horn_controller.h"
  #include "alarm_manager.h"
  #include "gps_module.h"
  #include "theft_detector.h"
  #include "sms_manager.h"
  #include "lte_manager.h"
  #include "device_schema.h"
  #include "motor_commands.h"
  #include "emergency_contacts.h"
  #include "bluetooth_commands.h"
  #include "motor_commands.h"

  LTEManager lte;
  static unsigned long lastLteReconnectAttemptMs = 0;
  const unsigned long LTE_RECONNECT_INTERVAL_MS = 15000;

  bool parkUpdatePending = false;
  bool parkUpdateValue = false;
  String parkLat = "0.0";
  String parkLng = "0.0";

  static unsigned long noMovementStartTime = 0;
  static bool autoParkActivated = false;

  static double lastSpeed = 0;
  static unsigned long crashStartTime = 0;

  const unsigned long CRASH_CONFIRM_TIME = 1500;
  static bool crashSMSSent = false;

  const bool parkAlarmEnabled = false;
  static bool prevTheftOrAccident = false;

  void setup()
  {
    Serial.begin(115200);

    pinMode(DEVICE_READY, OUTPUT);
    digitalWrite(DEVICE_READY, LOW);

    Serial.println("Initializing system...");
    Serial.println("FW_VERSION: " FW_VERSION);
    initBluetoothCommands();
    initMotorControl();

    Serial.println("Init LTE...");
    lte.begin();

    if (lte.connect())
    {
      Serial.println("LTE Connected");
      initFirebase();
      createDefaultDeviceStructure();
    }
    else
    {
      Serial.println("LTE Failed");
    }

    Serial.println("Init LED...");
    initLED();
    Serial.println("Init MPU6050...");
    initMPU6050();
    Serial.println("Init GPS...");
    initGPS();
    Serial.println("Init Battery...");
    initBattery();
    Serial.println("Init Horn...");
    initHorn();
    Serial.println("Init Theft Detector...");
    initTheftDetector();
    Serial.println("Init Theft Detector done");
    initSMS();
    Serial.println("Init SMS done");
    digitalWrite(DEVICE_READY, HIGH);
    Serial.println("System Ready");
    // sendSMS("+639129349567", "RideSafe Alert is ready! Device has restarted and is now online.");
  }

  void loop()
  {
    if (!lte.isConnected())
    {
      if (millis() - lastLteReconnectAttemptMs >= LTE_RECONNECT_INTERVAL_MS)
      {
        lastLteReconnectAttemptMs = millis();
        Serial.println("LTE Disconnected! Reconnecting...");

        if (lte.connect())
        {
          initFirebase();
          createDefaultDeviceStructure();
        }
      }
    }

    updateGPS();
    loopBluetoothCommands();
    loopMotorControl();
    loopFirebase();

    static unsigned long lastPrintContacts = 0;
    static unsigned long lastSendData = 0;
    static unsigned long lastGetData = 0;

    const unsigned long printInterval = 3000;
    const unsigned long sendInterval = 3000;

    String lat = "0.0";
    String lng = "0.0";
    double speed = 0.0;

    if (isGPSValid())
    {
      lat = getLatitude();
      lng = getLongitude();
      speed = getSpeedKmph();
    }
    else
    {
      Serial.println("No GPS Fix Yet");
    }

    float angle = getTiltAngleDeg();
    float impactForce = getImpactForce();

    bool accident = false;
    bool notCentered = false;

    if (angle > CENTER_TOLERANCE || angle < -CENTER_TOLERANCE)
      notCentered = true;

    bool tiltCrash = false;

    if (angle > DEG_THRESHOLD || angle < -DEG_THRESHOLD)
      tiltCrash = true;

    bool strongImpact = false;

    if (impactForce > 3.0)
      strongImpact = true;

    bool suddenStop = false;

    double speedDrop = lastSpeed - speed;

    if (lastSpeed > 25 && speedDrop > 20)
    {
      suddenStop = true;
    }

    bool highSpeedCrash = false;

    if (speed > 50 && tiltCrash)
    {
      highSpeedCrash = true;
    }

    bool crashCandidate = tiltCrash || suddenStop || highSpeedCrash || strongImpact;

    if (crashCandidate)
    {
      if (crashStartTime == 0)
        crashStartTime = millis();

      if (millis() - crashStartTime > CRASH_CONFIRM_TIME)
        accident = true;
    }
    else
    {
      crashStartTime = 0;
    }

    lastSpeed = speed;

    updateLED(notCentered, accident);
    bool parkMode = getParkModeStatus();

    updateTheftDetector(
        parkMode,
        lat,
        lng,
        isGPSValid());

    bool theftDetected = isTheftDetected();
    float movementDistance = getMovementDistance();
    bool findMotor = getFindMotorCommand();
    bool ignationState = getIgnitionState();

    bool currentTheftOrAccident = theftDetected || accident;
    bool triggerAlarm = currentTheftOrAccident && !prevTheftOrAccident;
    updateAlarm(triggerAlarm, findMotor);
    prevTheftOrAccident = currentTheftOrAccident;

    float batteryVoltage = getBatteryVoltage();
    float batteryPercent = getBatteryPercentage();

    Serial.print("Speed: ");
    Serial.println(speed);

    Serial.print("Angle: ");
    Serial.println(angle);

    Serial.print("ImpactForce: ");
    Serial.println(impactForce);

    Serial.print("Distance: ");
    Serial.println(movementDistance);

    Serial.print("Battery: ");
    Serial.print(batteryVoltage);
    Serial.print(" V | ");
    Serial.print(batteryPercent);
    Serial.println(" %");

    Serial.print("Find Motor: ");
    Serial.println(findMotor ? "YES" : "NO");
    Serial.print("Theft: ");
    Serial.println(theftDetected ? "YES" : "NO");
    // ===============================
    // AUTO PARK MODE
    // ===============================
    // unsigned long timeout = getAutoLockTimeout() * 60000UL;

    // if (speed > MOVEMENT_THRESHOLD)
    // {
    //   noMovementStartTime = 0;
    //   autoParkActivated = false;
    // }
    // else if (!autoParkActivated)
    // {
    //   if (!noMovementStartTime)
    //     noMovementStartTime = millis();

    //   if (millis() - noMovementStartTime >= timeout)
    //   {
    //     setParkMode(true);

    //     autoParkActivated = true;

    //     Serial.println(" Auto Park Mode Activated");
    //   }
    // }

    if (accident && !crashSMSSent)
    {
      crashSMSSent = true;

      int totalContacts = getEmergencyContactCount();

      Serial.println(" ACCIDENT DETECTED!");
      Serial.println("Sending SMS to emergency contacts...");

      String message = "RideSafe Accident Alert! ";

      if (isGPSValid())
      {
        message += "Coordenates: ";
        message += lat;
        message += ",";
        message += lng;
      }
      else
      {
        message += "Location unavailable (No GPS Fix)";
      }

      for (int i = 0; i < totalContacts; i++)
      {
        String number = getEmergencyContact(i);

        Serial.print("Sending SMS to: ");
        Serial.println(number);

        sendSMS(number, message);

        delay(5000);
      }

      Serial.println(" Accident SMS sent");
    }

    if (!accident)
    {
      crashSMSSent = false;
    }

    if (parkUpdatePending)
    {
      Serial.println("PROCESSING PARK UPDATE IN LOOP...");

      if (isGPSValid())
      {
        updateParkStatus(parkUpdateValue, lat, lng);
      }
      else
      {
        Serial.println("NO GPS → saving default location");
        updateParkStatus(parkUpdateValue, "0.0", "0.0");
      }

      parkUpdatePending = false;
    }

    Serial.println(" Sending Live Data...");

    sendLiveData(
        lat,
        lng,
        speed,
        impactForce,
        movementDistance,
        95,
        true,
        accident,
        theftDetected);
  }
