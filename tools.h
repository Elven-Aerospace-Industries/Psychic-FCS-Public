#include <Arduino.h>

// Printing ----------------------------------------------------------------
// Print message to the serial console with a timestamp
extern void printTimestamped(String message) {
  Serial.print(millis());
  Serial.print(": ");
  Serial.println(message);
}
// Same as printTimestamped, but without \n
extern void printTimestampedRaw(String message) {
  Serial.print(millis());
  Serial.print(": ");
  Serial.print(message);
}

// Altitude ----------------------------------------------------------------
// Calculate the altitude (in meters) above sea level using pressure in Pa
extern float calcAltitude(int pressurePa) {
  float hPa = 0;
  float altitudeFeet = 0;
  float altitudeMeters = 0;
  hPa = 0.01 * pressurePa;
  altitudeFeet = ((1 - pow((hPa / 1013.25), 0.190284)) * 145366.45);
  altitudeMeters = 0.3048 * altitudeFeet;
  return(altitudeMeters);
}
// Read the air pressure from the barometer in Pa
extern float readPressure() {
  barometer.measureTemperature();
  while(!barometer.hasValue()) {}
  barometer.getTemperature();
  barometer.measurePressure();
  while(!barometer.hasValue()) {}
  return(barometer.getPressure());
}
// Find the altitude of the vehicle above the launchsite in meters 
float calcFlightAlt() {
  return(calcAltitude(readPressure()) - groundAlt);
}

// Config ----------------------------------------------------------------
// Load config from external flash
extern void loadConfig() {
  printTimestamped("Starting config loader");
  SD.begin(SD_SS_PIN);
  File configFile;
  configFile = SD.open("config");
  if(configFile) {
    while (configFile.available()) {
      printTimestamped("Enrolling config from file");
      String sysParameter = configFile.readStringUntil('=');
      float sysParameterValue = configFile.readStringUntil('\n').toFloat();
      if (sysParameter == "launch_t_gee"){
        launch_t_gee = sysParameterValue;
      }
      else if (sysParameter == "launch_t_alt"){
        launch_t_alt = sysParameterValue;
      }
      else if (sysParameter == "DC_1_delay"){
        DC_1_delay = sysParameterValue;
      }
      else if (sysParameter == "DC_2_delay"){
        DC_2_delay = sysParameterValue;
      }
      else if (sysParameter == "DC_3_delay"){
        DC_3_delay = sysParameterValue;
      }
      else if (sysParameter == "DC_4_delay"){
        DC_4_delay = sysParameterValue;
      }
      else if (sysParameter == "radioFreq"){
        radioFreq = sysParameterValue;
      }
      else if (sysParameter == "mainChuteAlt"){
        mainChuteAlt = sysParameterValue;
      }
      else if (sysParameter == "apogee_delay"){
        apogee_delay = sysParameterValue;
      }
      else if (sysParameter == "ctest"){
        ctest = sysParameterValue;
      }
      else if (sysParameter == "servo_rest"){
        servo_rest = sysParameterValue;
      }
      else if (sysParameter == "servo_fire"){
        servo_fire = sysParameterValue;
      }
      else if (sysParameter == "servo_delay"){
        servo_delay = sysParameterValue;
      }
    }
  }
  else {
    printTimestamped("No config found, using pre-compiled config values");
  }

  configFile.close();

  File hamFile;
  hamFile = SD.open("ham");
  if(hamFile) {
    printTimestamped("Enrolling ham callsign from file");
    ham_callsign = hamFile.readStringUntil('\n');
  }
  else {
    printTimestamped("No ham callsign found, using ISM mode");
  }

  SD.end();
}
// Get the config the system is running on, and print to the serial console
extern void printConfigs() {
  printTimestamped("Active system configs");
  Serial.print("launch_t_gee=");
  Serial.println(launch_t_gee);
  Serial.print("launch_t_alt=");
  Serial.println(launch_t_alt);
  Serial.print("DC_1_delay=");
  Serial.println(DC_1_delay);
  Serial.print("DC_2_delay=");
  Serial.println(DC_2_delay);
  Serial.print("DC_3_delay=");
  Serial.println(DC_3_delay);
  Serial.print("DC_4_delay=");
  Serial.println(DC_4_delay);
  Serial.print("radioFreq=");
  Serial.println(radioFreq);
  Serial.print("mainChuteAlt=");
  Serial.println(mainChuteAlt);
  Serial.print("apogee_delay=");
  Serial.println(apogee_delay);
  Serial.print("ctest=");
  Serial.println(ctest);
  Serial.print("servo_rest=");
  Serial.println(servo_rest);
  Serial.print("servo_fire=");
  Serial.println(servo_fire);
  Serial.print("servo_delay=");
  Serial.println(servo_delay);
  Serial.print("ham_callsign=");
  Serial.println(ham_callsign);
}

// Telemetry ----------------------------------------------------------------
// Initialize the telemetry radio
extern void telemetryInit() {
  #if defined(heptagram)
  if (not(lock_radio)) {
    printTimestampedRaw("Starting telemetry on: ");
    Serial.print(radioFreq);
    Serial.println(" Hz");
    LoRa.setPins(PA8, PB2, -1);
    while (!LoRa.begin(radioFreq)) {
      printTimestamped("Boot failed, telemetry failure");
      delay(1000);
    }
    LoRa.end();
  }
  #endif
  #if defined(ke2)
  printTimestamped("Telemetry is not supported");
  #endif
}
// Send string data over the air
extern void transmitFlightData(String data) {
  #if defined(heptagram)
  if (radioFreq == 0.00) {
    printTimestamped("Telemetry is disabled");
  }
  else {
    if (not(ham_callsign == "EMPTY")) {
      Serial.print("HAM Callsign:" + ham_callsign + " ");
      tx_power = HAM_POWER;
    }
    else {
      tx_power = ISM_POWER;
    }
    printTimestampedRaw("Transmitting on: ");
    Serial.print(radioFreq);
    Serial.print(" Hz, at power level: ");
    Serial.print(tx_power);
    Serial.println(" dBm");
    LoRa.setTxPower(tx_power);
    LoRa.begin(radioFreq);
    LoRa.beginPacket();
    LoRa.println(data);
    LoRa.endPacket();
    LoRa.end();
  }
  #endif
  #if defined(ke2)
  printTimestamped("Telemetry is not supported");
  #endif
}



// Flight data ----------------------------------------------------------------
// Obtain all the raw flight data, and format it in a CSV format
speedcalc sc;
extern String formatFlightData() {
  String dataBuffer = "";
  dataBuffer = dataBuffer + millis();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + calcFlightAlt();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + imu.getAngleX();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + imu.getAngleY();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + imu.getAngleZ();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + imu.getAccX();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + imu.getAccY();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + imu.getAccZ();
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + String(GPSlat, 6);
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + String(GPSlng, 6);
  #if defined(heptagram)
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + String(analogRead(CH1_ADC));
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + String(analogRead(CH2_ADC));
  #endif
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + String(sc.speed(calcFlightAlt()));
  dataBuffer = dataBuffer + ",";
  dataBuffer = dataBuffer + String(GPSsat, 2);
  dataBuffer = dataBuffer + ",";
  ham_callsign.trim();
  dataBuffer = dataBuffer + ham_callsign;
  return(dataBuffer);
}
// Store string data to external flash
extern void storeFlightData(String data) {
  File writingFile;
  if (SD.begin(SD_SS_PIN)) {
    writingFile = SD.open("flight", FILE_WRITE);
    #if defined(ke2)
    writingFile.seek(writingFile.size());
    #endif
    writingFile.println(data);
    writingFile.close();
  }
  SD.end();
}

// Radio command ----------------------------------------------------------------
// Listens for commands sent over the air via radio
extern void radioCMDinit() {
  #if defined(heptagram)
  if (radioFreq == 0.00) {
    printTimestamped("Telemetry is disabled");
  }
  else {
    printTimestampedRaw("Listening on: ");
    Serial.print(radioFreq);
    Serial.println(" Hz");
    LoRa.begin(radioFreq);
  }
  #endif
}

Servo apogeeServoObj;
Servo mainServoObj;

extern void toolsServoInit() {
  apogeeServoObj.attach(APOGEE_SERVO);
  mainServoObj.attach(MAIN_SERVO);
  apogeeServoObj.write(servo_rest);
  mainServoObj.write(servo_rest);
}

extern void radioCMDhandler() {
  // try to parse packet
  String radioCMDbuffer = "----------------";
  int radioCMDcounter = 0;
  int packetSize = LoRa.parsePacket();

  if (packetSize) {
    // read packet
    while (LoRa.available()) {
      if (radioCMDcounter > 15) {
        printTimestamped("Warning: radio command overflowed");
        break;
      }
      else {
        radioCMDbuffer[radioCMDcounter] = ((char)LoRa.read());
        radioCMDcounter++;
      }
    }
    if (not(radioCMDbuffer == "----------------")) {
      printTimestampedRaw("Recieved command: ");
      Serial.println(radioCMDbuffer);

      if (radioCMDbuffer.indexOf("FIRE_1_ONE") > -1) {
        printTimestamped("Firing channel 1");
        // DC
        digitalWrite(CH1, 1);
        delay(DC_1_delay);
        digitalWrite(CH1, 0);
        // Servo
        apogeeServoObj.write(servo_fire);
        delay(servo_delay);
        apogeeServoObj.write(servo_rest);
      }
      else if (radioCMDbuffer.indexOf("FIRE_2_TWO") > -1) {
        printTimestamped("Firing channel 2");
        // DC
        digitalWrite(CH2, 1);
        delay(DC_2_delay);
        digitalWrite(CH2, 0);
        // Servo
        mainServoObj.write(servo_fire);
        delay(servo_delay);
        mainServoObj.write(servo_rest);
      }
    }
    LoRa.beginPacket();
    LoRa.println(formatFlightData());
    LoRa.endPacket();
  }
}