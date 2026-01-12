#if defined(SELF_TEST)

#include <Arduino.h>

String currentTest = "IDLE";

void imuTest() {
  imu.update();
  Serial.print(imu.getAngleX());
  Serial.print("  ");
  Serial.print(imu.getAngleY());
  Serial.print("  ");
  Serial.print(imu.getAngleZ());
  Serial.println("  ");
}

void baroTest() {
  Serial.print("Pressure: ");
  float pressure = readPressure();
  Serial.print(pressure);
  Serial.print(" Pa    Altitude: ");
  Serial.print(calcAltitude(readPressure()));
  Serial.print(" Relative altitude: ");
  Serial.print(calcFlightAlt());
  Serial.println(" m");
}

void GPSrawTest() {
  while (GPSserial.available()) {
    Serial.write(GPSserial.read());
  }
}

void flightDataTest() {
  dataHandler.run(formatFlightData(), String(0));
}

void testStateTransitionCheck(String nextState) {
  if (Serial.available()) {
    currentTest = nextState;
    while(Serial.available()) {Serial.read();}
  }
}

void selfTestLaunchDetect() {
  if (startTest) {
    currentTest = "IMU";
    while(Serial.available()) {Serial.read();}
    vehicleLaunched = 1;
  }
}

void selfTestMain() {
  if (currentTest == "IMU") {
    imuTest();
    testStateTransitionCheck("BARO");
  }
  else if (currentTest == "BARO") {
    baroTest();
    testStateTransitionCheck("GPS_RAW");
  }
  else if (currentTest == "GPS_RAW") {
    GPSenable = 0;
    GPSrawTest();
    testStateTransitionCheck("DATA");
  }
  else if (currentTest == "DATA") {
    GPSenable = 1;
    flightDataTest();
  }
}

#endif