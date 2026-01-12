#include "Arduino.h"

class cliEngine {
  public:
    cliEngine();
    void handleCMD();
};

cliEngine::cliEngine() {
}

void printDirectory(File dir, int numTabs) { // Copied from Arduino SD listfiles
  while (true) {
    File entry =  dir.openNextFile();
    if (! entry) {
      // no more files
      break;
    }
    for (uint8_t i = 0; i < numTabs; i++) {
      Serial.print('\t');
    }
    Serial.print(entry.name());
    if (entry.isDirectory()) {
      Serial.println("/");
      printDirectory(entry, numTabs + 1);
    } 
    else {
      // files have sizes, directories do not
      Serial.print("\t\t");
      Serial.println(entry.size(), DEC);
    }
    entry.close();
  }
}

void cliEngine::handleCMD() {
  #if defined(heptagram)
  File writingFile;
  if (Serial.available()) {
    String command = Serial.readStringUntil(' ');
    String argu = Serial.readStringUntil(' ');
    String data = Serial.readStringUntil('\n');

    if (command == "write-flash") {
      Serial.print("Writing to ");
      Serial.println(argu);
      if (SD.begin(SD_SS_PIN)) {
        Serial.println("SD ready");
        writingFile = SD.open(argu, FILE_WRITE);
        if (writingFile) {
          Serial.println("File opened");
          writingFile.println(data);
          Serial.println("File written");
          writingFile.close();
          Serial.println("File closed");
        }
        else{
          Serial.println("Failed to open file");
        }
      }
      else {
        Serial.println("SD start failed");
      }
      SD.end();
    }

    else if (command == "ls") {
      SD.begin(SD_SS_PIN);
      File root;
      root = SD.open("/");
      printDirectory(root, 0);
      root.close();
      SD.end();
    }
    else if (command == "cat") {
      SD.begin(SD_SS_PIN);
      File dataFile;
      dataFile = SD.open(argu);
      if (dataFile) {
        while(dataFile.available()) {
          Serial.write(dataFile.read());
        }
      }
      else {
        Serial.println("No such file");
      }
      dataFile.close();
      SD.end();
    }
    else if (command == "rm") {
      SD.begin(SD_SS_PIN);
      if (SD.exists(argu)) {
        SD.remove(argu);
        Serial.print("Deleted ");
        Serial.println(argu);
      }
      else {
        Serial.println("No such file");
      }
      SD.end();
    }

    else if (command == "mute") {
      mute = 1;
      noTone(ADC_PIN);
    }
    else if (command == "test") {
      startTest = 1;
    }
    else if (command == "read-config") {
      printConfigs();
    }
    else if (command == "reboot") {
      Serial.println("Rebooting");
      delay(100);
      NVIC_SystemReset();
    }
    else if (command == "about") {
      Serial.println(FW_VERSION);
    }

    else {
      Serial.println("Command not found");
    }
  }
  #endif
}