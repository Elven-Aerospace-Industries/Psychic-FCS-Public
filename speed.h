#include <Arduino.h>

class speedcalc {
  public:
    speedcalc();
    float speed(float altitude);
  private:
    float oldAlt;
    float oldTime; 
    float altDelta;
    float timeDelta;
    float currentTime;
};

speedcalc::speedcalc() {
  oldAlt = 0.0;
  oldTime = 0.0;
  altDelta = 0.0;
  timeDelta = 0.0;
  currentTime = 0.0;
}

float speedcalc::speed(float altitude) {
  currentTime = millis();
  altDelta  = altitude - oldAlt;
  timeDelta = currentTime - oldTime;
  oldAlt = altitude;
  oldTime = currentTime;
  return(altDelta / (timeDelta / 1000));
}