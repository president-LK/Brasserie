#include "esp32-hal-gpio.h"
// Libraries for SD card
//#include "HardwareSerial.h"
#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
//#include <SdFat.h>


#define SD_CLK_PIN 14
#define SD_MISO_PIN 12
#define SD_MOSI_PIN 13
#define SD_CS_PIN 16

SPIClass SPI2(HSPI);

// Variables to hold sensor readings
String dataMessage;

// Initialize SD card
void initSDCard(){
  pinMode(SD_CS_PIN, OUTPUT);
  SPI2.begin(SD_CLK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  if (!SD.begin(SD_CS_PIN, SPI2)) {
    Serial.println("Card Mount Failed");
    u8g2.firstPage();
    do {
      u8g2.drawStr(5, 50, "Inserer une carte SD");
      u8g2.nextPage();
      delay(100);
    }while (!SD.begin(SD_CS_PIN, SPI2));
    return;
  }
  else {
    Serial.println("Card Mounted");
  }
}

// Write to the SD card
void writeFile(fs::FS &fs, const char * path, const char * message) {
  Serial.printf("Writing file: %s\n", path);

  File file = fs.open(path, FILE_WRITE);
  if(!file) {
    Serial.println("Failed to open file for writing");
    return;
  }
  if(file.print(message)) {
    Serial.println("File written");
  } else {
    Serial.println("Write failed");
  }
  file.close();
}

// Append data to the SD card
void appendFile(fs::FS &fs, const char * path, const char * message) {
  Serial.printf("Appending to file: %s\n", path);

  File file = fs.open(path, FILE_APPEND);
  if(!file) {
    Serial.println("Failed to open file for appending");
    return;
  }
  if(file.print(message)) {
    Serial.println("Message appended");
    Serial.println();
  } else {
    Serial.println("Append failed");
    Serial.println();
  }
  file.close();
}

void deleteFile(fs::FS &fs, const char * path){
  Serial.printf("Deleting file: %s\n", path);
  if(fs.remove(path)){
    Serial.println("File deleted");
  } else {
    Serial.println("Delete failed");
  }
}

void readFile(fs::FS &fs, const char * path){
  Serial.printf("Reading file: %s\n", path);

  File file = fs.open(path);
  if(!file){
    Serial.println("Failed to open file for reading");
    return;
  }

  Serial.print("Read from file: ");
  dataMessage = "";
  while(file.available()){
    dataMessage = dataMessage + file.read();
  }
  file.close();
}
