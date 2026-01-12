#include "Arduino.h"

class audio  {
  public:
    int speakerPin;
    audio(int pin);
    void startupBeep();
    void standbyBeep(int count);
    void longBeep();
    void mute();
};

audio::audio(int pin)  {
  speakerPin = pin;
  pinMode(speakerPin, OUTPUT);
}

void audio::startupBeep() {
  for (int i = 0; i < 4; i++)  {
    tone(speakerPin, 1000);
    delay(50);
    noTone(speakerPin);
    delay(50);
  }
}

void audio::standbyBeep(int count) {
  if ((count >= 0) and (count < 2)){
    tone(speakerPin, 2000);
  }
  else if ((count >= 2) and (count < 4)){
    tone(speakerPin, 1000);
  }
  else if ((count >= 4) and (count < 6)){
    tone(speakerPin, 2000);
  }
  else if ((count >= 6) and (count < 8)){
    tone(speakerPin, 1000);
  }
  else if ((count >= 8) and (count < 10)){
    tone(speakerPin, 2000);
  }

  else if ((count >= 10) and (count < 20)){
    noTone(speakerPin);
  }
}

void audio::longBeep() {
  tone(speakerPin, 1000);
  delay(100);
  noTone(speakerPin);
  delay(100);
  tone(speakerPin, 1000);
  delay(100);
  noTone(speakerPin);
}

void audio::mute() {
  noTone(speakerPin);
}