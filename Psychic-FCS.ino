/*
    Open-source multipurpose flight control system firmware
    Copyright (C) 2025  Rowan Zhang

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License version 3 as published by
    the Free Software Foundation

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License along
    with this program; if not, see <https://www.gnu.org/licenses/>.
*/

#include <Arduino.h> // LGPLv2.1

// Config parameters

// Product name
//#define ke2
//#define heptagram_micro
#define heptagram

// Vehicle type
//#define SELF_TEST
#define DUMB_BOOSTER

#define ISM_POWER 13 // dBm
#define HAM_POWER 20 // dBm

// Factory tuning values 
extern float launch_t_gee  = 5;     // gee of gravitational acceleration
extern float launch_t_alt  = 20;    // m
extern float DC_1_delay    = 50;    // ms
extern float DC_2_delay    = 50;    // ms
extern float DC_3_delay    = 50;    // ms
extern float DC_4_delay    = 50;    // ms
extern float radioFreq     = 433E6; // Hz
extern float mainChuteAlt  = 300;   // m
extern float apogee_delay  = 100;   // ms
extern float ctest         = 0;
extern float servo_rest    = 0;     // degrees
extern float servo_fire    = 90;    // degrees
extern float servo_delay   = 1000;  // ms
extern String ham_callsign = "EMPTY";
extern int   tx_power      = ISM_POWER;
extern bool  lock_radio    = 0;

#include <Wire.h>              // LGPLv2.1
#include <BMP180I2C.h>         // LGPLv2.1
#include <MPU6050_light.h>     // MIT
#include <HardwareSerial.h>    // LGPLv2.1
#include <TinyGPSPlus.h>       // LGPLv2.1
#include <SPI.h>               // LGPLv2.1
#include <LoRa.h>              // MIT
#include <Servo.h>
#if defined(heptagram)
#include <SD.h>                // GPLv3
#endif
#if defined(ke2)
#include <STM32SD.h>           // GPLv3
#endif

#ifdef heptagram
#define SD_SS_PIN         PA0
#define ADC_PIN           PA4
#define CH1               PB14  // Apogee
#define CH2               PA15  // Main
#define CH3               PB4
#define CH4               PB12
#define CLI_PIN           PB3
#define EJECTION_TEST_PIN PB7
#define CH1_ADC           PB0
#define CH2_ADC           PA6
#endif

#ifdef ke2
#define SD_SS_PIN    PC2  // SD Detect
#define ADC_PIN      PC7
#define CH1          PA8  // Apogee
#define CH2          PB5  // Main
#define CH3          PA3
#define CH4          PA4
#define CLI_PIN      PC6
#endif

#define APOGEE_SERVO      PA9
#define MAIN_SERVO        PA10

extern MPU6050 imu(Wire);
extern BMP180I2C barometer(0x77);
#if defined(heptagram)
extern HardwareSerial GPSserial(PB15, PB6);
#endif
#if defined(ke2)
extern HardwareSerial GPSserial(PA1, PA0);
#endif
TinyGPSPlus gps;

extern String FW_VERSION = "Elven Aerospace Industries Psychic FCS Firmware version Release v4.1 stable (The HAM radio update)";
extern bool startTest = 0;
extern bool vehicleLaunched = 0;
extern bool mute = 0;
extern bool GPSenable = 1;
extern float groundAlt = 0;
extern double GPSlat = 0;
extern double GPSlng = 0;
extern double GPSsat = 0;
int beepCounter = 0;
int timer = 0;

#include "speed.h"
#include "tools.h"
#include "flightData.h"
#include "audio.h"
#include "cli.h"

audio speaker(ADC_PIN);
cliEngine cli;
flightDataHandler dataHandler;

#include "vehicles/selfTest.h"
#include "vehicles/dumbBooster.h"

void setup() {
  // Boot and system startup

  #ifdef heptagram_micro
  radioFreq = 0.00;
  lock_radio = 1;
  #endif

  Serial.begin(115200);
  speaker.startupBeep();
  delay(1000);
  speaker.longBeep();
  Serial.print("BOOT: ");
  Serial.println(FW_VERSION);

  // Telemetry init, need to be done before the SD, so as to set up the SPI bus
  telemetryInit();

  // Configs
  loadConfig();
  printConfigs();

  // Telemetry test
  transmitFlightData("test");

  // Flight data
  storeFlightData(FW_VERSION);
  storeFlightData("uptime,alt,ax,ay,az,acx,acy,acz,lat,lng,adc1,adc2,speed,sats,ham_callsign,state");

  // GPIO and deployment channels
  pinMode(CH1, OUTPUT);
  pinMode(CH2, OUTPUT);
  pinMode(CH3, OUTPUT);
  pinMode(CH4, OUTPUT);
  digitalWrite(CH1, 0);
  digitalWrite(CH2, 0);
  digitalWrite(CH3, 0);
  digitalWrite(CH4, 0);
  toolsServoInit();

  // I2C
  #if defined(heptagram)
  Wire.setSDA(PB10);
  Wire.setSCL(PB8);
  #endif
  Wire.begin();

  // IMU init  
  printTimestamped("Starting IMU");
  imu.upsideDownMounting = true;
  while(imu.begin()!=0){
    printTimestamped("SYSTEM PANIC: IMU STARTUP FAILED");
    delay(1000);
  } // stop everything if could not connect to MPU6050
  printTimestamped("Calculating offsets, do not move the computer");
  delay(1000);
  imu.calcOffsets(true,true); // gyro and accelero
  printTimestamped("IMU Operational");
  speaker.longBeep();

  // Barometer init
  printTimestamped("Starting barometer");
  while (!barometer.begin()) {
    Serial.println("SYSTEM PANIC: Barometer start failed");
    delay(100);
  }
  barometer.resetToDefaults();
  barometer.setSamplingMode(BMP180MI::MODE_UHR);
  delay(100);
  groundAlt = calcAltitude(readPressure());
  speaker.longBeep();

  // GPS init
  printTimestamped("Starting GPS");
  GPSserial.begin(9600);
  speaker.longBeep();

  printTimestamped("System operational");

  // Manual CLI
  pinMode(CLI_PIN, INPUT_PULLUP);
  digitalWrite(CLI_PIN, 1);
  while (digitalRead(CLI_PIN) == 0) {
    cli.handleCMD();
  }


  // Pre-flight checks

  // DC channel check
  #if defined(heptagram)
  #if defined(DUMB_BOOSTER)
  pinMode(CH1_ADC, INPUT);
  pinMode(CH2_ADC, INPUT);
  while ((analogRead(CH1_ADC) < 100) or (analogRead(CH2_ADC) < 100)) {
    imu.update();
    dataHandler.run(formatFlightData(), String(state));
    cli.handleCMD();
    if (analogRead(CH1_ADC) < 100) {
      Serial.print("No apogee CH1: ");
      tone(speaker.speakerPin, 1000);
      delay(50);
      noTone(speaker.speakerPin);
      delay(50);
    }
    if (analogRead(CH2_ADC) < 100) {
      Serial.print("No main CH2: ");
      tone(speaker.speakerPin, 1000);
      delay(100);
      noTone(speaker.speakerPin);
      delay(50);
    }
    if (ctest < 0.0) {
      break;
    }
    Serial.println("");
  }
  #endif
  #endif

  // Ejection test
  pinMode(EJECTION_TEST_PIN, INPUT_PULLUP);
  digitalWrite(EJECTION_TEST_PIN, 1);
  radioCMDinit();
  while (digitalRead(EJECTION_TEST_PIN) == 0) {
    radioCMDhandler();
  }
  LoRa.end();


  // Launch detect
  while (!vehicleLaunched) {
    if (GPSenable) {
      while(GPSserial.available()) {
        gps.encode(GPSserial.read());
      }
      GPSlat = gps.location.lat();
      GPSlng = gps.location.lng();
      GPSsat = gps.satellites.value();
    }
    if ((millis() - timer) > 5) {
      // Vehicle triggers
      #if defined(SELF_TEST)
        selfTestLaunchDetect();
      #endif
      #if defined(DUMB_BOOSTER)
        dumbBoosterLaunchDetect();
      #endif
      
      cli.handleCMD();
      if (!mute) {
        speaker.standbyBeep(beepCounter);
        beepCounter++;
        if (beepCounter > 20) {
          beepCounter = 0;
        }
        timer = millis();
      }
    }
  }
  speaker.mute();
}

void loop() {
  imu.update();
  if (GPSenable) {
    while(GPSserial.available()) {
      gps.encode(GPSserial.read());
    }
    GPSlat = gps.location.lat();
    GPSlng = gps.location.lng();
    GPSsat = gps.satellites.value();
  }
  // Vehicle types
  #if defined(SELF_TEST)
    selfTestMain();
  #endif
  #if defined(DUMB_BOOSTER)
    dumbBoosterMain();
  #endif

  timer = millis();

}