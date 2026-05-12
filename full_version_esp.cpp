#include <WiFi.h>
#include <WiFiUdp.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

WiFiUDP udp;
const char* matlab_ip = "192.168.1.x"; // ← Change!
const int   udpPort   = 4210;

const char* networks[3][2] = {
  {"HUAWEI P40",  "Pakistan1234"},
  {"Fast Faculty",   "Faculty@Fast987"},
  {"Home Sweet Home",   "09121974"}
};

#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLECharacteristic* pCharacteristic;
bool deviceConnected = false;
char lastCmd = 'S';

class MyCallbacks: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) {
    // ← FIXED: use std::string properly
    std::string value = std::string(pChar->getValue().c_str());
    if (value.length() > 0) {
      lastCmd = value[0];
    }
  }
};

class MyServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println("Phone Connected!");
  }
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    BLEDevice::startAdvertising();
    Serial.println("Disconnected! Advertising...");
  }
};

void setupBLE() {
  BLEDevice::init("RCCar");
  BLEServer* pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService* pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  pCharacteristic->setCallbacks(new MyCallbacks());
  pService->start();
  BLEDevice::startAdvertising();
  Serial.println("BLE Ready! Name: RCCar");
}

void connectWiFi() {
  for (int i = 0; i < 3; i++) {
    Serial.print("Trying: ");
    Serial.println(networks[i][0]);
    WiFi.begin(networks[i][0], networks[i][1]);
    int tries = 0;
    while (WiFi.status() != WL_CONNECTED && tries < 10) {
      delay(500);
      Serial.print(".");
      tries++;
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nWiFi Connected!");
      Serial.print("ESP32 IP: ");
      Serial.println(WiFi.localIP());
      Serial.println("Run ipconfig on PC and update matlab_ip!");
      return;
    }
    WiFi.disconnect();
    delay(500);
  }
  Serial.println("No WiFi found!");
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17);
  connectWiFi();
  udp.begin(udpPort);
  setupBLE();
  Serial.println("ESP32 Fully Ready!");
}

void loop() {
  // Send command to Arduino
  if (lastCmd != 'S') {
    Serial2.print(lastCmd);
    delay(100);
    lastCmd = 'S';
    Serial2.print('S');
  }

  // Forward Arduino data to MATLAB
  while (Serial2.available()) {
    String data = Serial2.readStringUntil('\n');
    data.trim();
    if (data.length() > 0) {
      udp.beginPacket(matlab_ip, udpPort);
      udp.print(data);
      udp.print('\n');
      udp.endPacket();
      Serial.println(data); // Debug
    }
  }
}