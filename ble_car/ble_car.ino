#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// --- UUIDs for the Service ---
#define SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

BLECharacteristic *pRxCharacteristic;
bool deviceConnected = false;

// --- Motor A connections (Left) ---
int enA = 14;
int in1 = 27;
int in2 = 26;

// --- Motor B connections (Right) ---
int enB = 32;
int in3 = 33;
int in4 = 25;

// --- IR Sensor connections ---
const int irLeft = 13;
const int irRight = 34;

// --- PWM properties (ESP32 Core v3.0+) ---
const int freq = 1000;
const int pwmChannelA = 0;
const int pwmChannelB = 1;
const int resolution = 8;

// --- Speed Settings ---
int speedForwardRight = 180;
int speedForwardLeft = 200;
int speedRotateLeft = 170;
int speedRotateRight = 150;

// --- Forward Declarations ---
void moveForward();
void turnLeft();
void turnRight();
void stopMotors();
void parseCommand(String data);

// --- BLE Callbacks ---
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) {
    deviceConnected = true;
  };
  void onDisconnect(BLEServer *pServer) {
    deviceConnected = false;
    BLEDevice::startAdvertising();
  }
};

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    // --- FIX IS HERE: We now use 'String' directly ---
    String data = pCharacteristic->getValue();

    if (data.length() > 0) {
      data.trim();  // Remove whitespace

      // Remove the '*' if it exists
      if (data.endsWith("*")) {
        data.remove(data.length() - 1);
      }

      if (data.length() >= 3) {
        parseCommand(data);
      }
    }
  }
};

void setup() {
  Serial.begin(115200);

  // Set Pins
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  pinMode(irLeft, INPUT);
  pinMode(irRight, INPUT);

  // Configure PWM (ESP32 Core 3.0 Syntax)
  ledcAttachChannel(enA, freq, resolution, pwmChannelA);
  ledcAttachChannel(enB, freq, resolution, pwmChannelB);

  stopMotors();

  // --- BLE Setup ---
  BLEDevice::init("Robotic Car ESP32");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  pRxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID_RX,
    BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  pRxCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  BLEDevice::startAdvertising();

  Serial.println("Waiting for BLE connection...");
}

void loop() {
  // Read sensor values
  int leftValue = digitalRead(irLeft);
  int rightValue = digitalRead(irRight);

  // Logic: 0 (LOW) = Black Line, 1 (HIGH) = White Surface
  if (leftValue == HIGH && rightValue == HIGH) {
    moveForward();
  } else if (leftValue == LOW && rightValue == HIGH) {
    turnRight();
  } else if (leftValue == HIGH && rightValue == LOW) {
    turnLeft();
  } else if (leftValue == LOW && rightValue == LOW) {
    stopMotors();
  }

  delay(10);
}

void parseCommand(String data) {
  // Expected format: "LS100" (The * was stripped in the callback)
  String command = data.substring(0, 2);
  int value = data.substring(2).toInt();

  // Clamp
  if (value > 255) value = 255;
  if (value < 0) value = 0;

  if (command == "LS") {
    speedForwardLeft = value;
    Serial.printf("Updated Left Speed: %d\n", value);
  } else if (command == "LR") {
    speedRotateLeft = value;
    Serial.printf("Updated Left Rotate: %d\n", value);
  } else if (command == "RS") {
    speedForwardRight = value;
    Serial.printf("Updated Right Speed: %d\n", value);
  } else if (command == "RR") {
    speedRotateRight = value;
    Serial.printf("Updated Right Rotate: %d\n", value);
  }
}

void moveForward() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  ledcWrite(enA, speedForwardLeft);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  ledcWrite(enB, speedForwardRight);
}

void turnLeft() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  ledcWrite(enA, 0);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  ledcWrite(enB, speedRotateRight);
}

void turnRight() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  ledcWrite(enA, speedRotateLeft);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  ledcWrite(enB, 0);
}

void stopMotors() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  ledcWrite(enA, 0);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  ledcWrite(enB, 0);
}