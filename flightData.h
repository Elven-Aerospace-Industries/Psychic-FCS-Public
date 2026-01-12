#include <Arduino.h>

// Helper function to store and send any string data
class flightDataHandler {
  public:
    flightDataHandler();
    void run(String data, String state);
  private:
    int counter;
    int FDstate;
    int FD_STATE_OFF;
    int FD_STATE_SD;
};

flightDataHandler::flightDataHandler() {
  counter = 0;
  FDstate = 0;
  FD_STATE_OFF  = 0;
  FD_STATE_SD   = 1;
}

void flightDataHandler::run(String data, String state) {
  if (FDstate == FD_STATE_OFF) {
    if (counter == 1) {
      FDstate = FD_STATE_SD;
    }
  }

  else if (FDstate == FD_STATE_SD) {
    if (counter < 5) {
      storeFlightData(data + "," + state);
      printTimestamped("Stored: " + data + "," + state);
    }
    else {
      storeFlightData(data + "," + state);
      transmitFlightData(data + "," + state);
      counter = 0;
      FDstate = FD_STATE_OFF;
    }
  }

  counter++;
}

  
  