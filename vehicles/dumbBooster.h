#if defined(DUMB_BOOSTER)

#include <Arduino.h>

#define DB_STATE_PAD          0
#define DB_STATE_ASCENT       1
#define DB_STATE_APOGEE_DELAY 2
#define DB_STATE_DESCENT      3
#define DB_STATE_MAIN_CHUTE   4
#define DB_STATE_GROUND_HIT   5

int state = 0;

void dumbBoosterLaunchDetect() {
  float dx = 0.0;
  float dy = 0.0;
  float dz = 0.0;
  float dr = 0.0;
  imu.update();
  dx = imu.getAccX();
  dy = imu.getAccY();
  dz = imu.getAccZ();
  dr = pow(dx, 2.0) + pow(dy, 2.0) + pow(dz, 2.0);
  dr = pow(dr, 0.5);

  dataHandler.run(formatFlightData(), String(state));

  if ((dr > launch_t_gee) or (calcFlightAlt() > launch_t_alt)) {
    state = DB_STATE_ASCENT;
    vehicleLaunched = 1;
  }
}

float maxAlt = 0;
int apogeeTime = 0;

void dumbBoosterMain() {
  imu.update();
  dataHandler.run(formatFlightData(), String(state));
  Serial.println(String(maxAlt) + " " + String(calcFlightAlt()) + " " + String(maxAlt - calcFlightAlt()));

  if (state == DB_STATE_ASCENT) {
    // If current altitude is greater than max altitude, then update
    if (calcFlightAlt() > maxAlt) {
      maxAlt = calcFlightAlt();
    }
    // If current altitude is smaller than max altitde, then transition to apogee state
    else if ((maxAlt - calcFlightAlt()) > 10) {
      apogeeTime = millis();
      state = DB_STATE_APOGEE_DELAY;
    }
  }
  else if (state == DB_STATE_APOGEE_DELAY) {
    if ((millis() - apogeeTime) > apogee_delay) {
      // DC
      digitalWrite(CH1, 1);
      delay(DC_1_delay);
      digitalWrite(CH1, 0);
      // Servo
      apogeeServoObj.write(servo_fire);
      delay(servo_delay);
      apogeeServoObj.write(servo_rest);
      state = DB_STATE_DESCENT;
    }
    else if ((maxAlt - calcFlightAlt()) < 10) {
      maxAlt = calcFlightAlt();
      state = DB_STATE_ASCENT;
    }
  }
  else if (state == DB_STATE_DESCENT) {
    if (calcFlightAlt() < mainChuteAlt) {
      // DC
      digitalWrite(CH2, 1);
      delay(DC_2_delay);
      digitalWrite(CH2, 0);
      // Servo
      mainServoObj.write(servo_fire);
      delay(servo_delay);
      mainServoObj.write(servo_rest);
      state = DB_STATE_GROUND_HIT;
    }
  }
  else if (state == DB_STATE_GROUND_HIT) {
    pinMode(PC13, OUTPUT);
    digitalWrite(PC13, 1);
    delay(100);
    digitalWrite(PC13, 0);
    delay(100);
  }
}

#endif