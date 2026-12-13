#include "BluetoothSerial.h"

BluetoothSerial SerialBT;


// --- Motor A connections (Left Motor usually) ---
int enA = 14;   // ENA pin
int in1 = 27;   // IN1 pin
int in2 = 26;   // IN2 pin

// --- Motor B connections (Right Motor usually) ---
int enB = 32;   // ENB pin
int in3 = 33;   // IN3 pin
int in4 = 25;   // IN4 pin

// --- IR Sensor connections ---
const int irLeft = 13;  // Left IR Sensor
const int irRight = 34; // Right IR Sensor (Note: Pin 34 is Input Only, no internal Pull-up)

// --- PWM properties ---
const int freq = 1000;        // PWM frequency
const int pwmChannelA = 0;    // PWM channel for motor A
const int pwmChannelB = 1;    // PWM channel for motor B
const int resolution = 8;     // 8-bit resolution (0-255)

// --- Speed Settings ---
// Line followers need slower speeds to react to curves.
// Adjust these values (0-255) if the robot is too fast or too slow.
int speedForwardRight = 180;
int speedForwardLeft = 200; 
int speedRotateLeft = 170;
int speedRotateRight = 150; 

void setup() {
  // Set motor control pins to outputs
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  
  // Set IR Sensor pins to inputs
  pinMode(irLeft, INPUT);
  pinMode(irRight, INPUT);

  // Configure PWM using the new API (ESP32 Core v3.0+)
  ledcAttachChannel(enA, freq, resolution, pwmChannelA);
  ledcAttachChannel(enB, freq, resolution, pwmChannelB);
  
  // Start with motors off
  stopMotors();
  SerialBT.begin("Robotic Car ESP32");
}

void loop() {
  if (SerialBT.available()) {
    
    // 3. Read the incoming data until a Newline character ('\n')
    // IMPORTANT: Your app/terminal must send a newline at the end of the command!
    String incomingData = SerialBT.readStringUntil('*');
    
    // Clean up the data (remove whitespace/newlines from ends)
    incomingData.trim();
    
    // 4. Parse the data if it is valid length (Prefix + at least 1 digit)
    if (incomingData.length() >= 3) {
      parseCommand(incomingData);
    }
  }

  // Read sensor values
  // 0 (LOW) usually means BLACK line detected
  // 1 (HIGH) usually means WHITE surface detected
  int leftValue = digitalRead(irLeft);
  int rightValue = digitalRead(irRight);

  // --- LOGIC: Black Line on White Surface ---
  
  // Case 1: Both sensors see White (Background) -> Go Forward
  if (leftValue == HIGH && rightValue == HIGH) {
    moveForward();
  }
  // Case 2: Left sensor sees Black (Line) -> Turn Left
  else if (leftValue == LOW && rightValue == HIGH) {
    turnRight();
  }
  // Case 3: Right sensor sees Black (Line) -> Turn Right
  else if (leftValue == HIGH && rightValue == LOW) {
    turnLeft();
  }
  // Case 4: Both sensors see Black (Stop Line/Cross) -> Stop
  else if (leftValue == LOW && rightValue == LOW) {
    stopMotors();
  }
  
  // Small delay for stability
  delay(10);
}

// --- Movement Functions ---
void parseCommand(String data) {
  // Get Command (first 2 chars) and Value (rest of the string)
  String command = data.substring(0, 2);
  int value = data.substring(2).toInt();

  // Safety Clamp (0-255)
  if (value > 255) value = 255;
  if (value < 0) value = 0;

  // Check which command was sent and update the motor
  if (command == "LS") {
    speedForwardLeft = value;
    Serial.print("Left Speed set to: ");
    Serial.println(speedForwardLeft);
    
  } else if (command == "LR") {
    speedRotateLeft = value;
    Serial.print("Left Rotate set to: ");
    Serial.println(speedRotateLeft);
    
  } else if (command == "RS") {
    speedForwardRight = value;
    Serial.print("Right Speed set to: ");
    Serial.println(speedForwardRight);
    
  } else if (command == "RR") {
    speedRotateRight = value;
    Serial.print("Right Rotate set to: ");
    Serial.println(speedRotateRight);
    
  } else {
    // Debugging: Print unknown commands to see if " LS" (space) is happening
    Serial.print("Unknown Command: '");
    Serial.print(command);
    Serial.println("'");
  }
}

void moveForward() {
  // Motor A Forward
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  ledcWrite(enA, speedForwardLeft);

  // Motor B Forward
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  ledcWrite(enB, speedForwardRight);
}

void turnLeft() {
  // To turn left: Stop/Reverse Left Motor, Run Right Motor
  // Pivot Turn (Left motor stops, Right moves) is usually smoother for line following
  
  // Motor A Stop (or reverse for sharp turn)
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  ledcWrite(enA, 0); 

  // Motor B Forward
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  ledcWrite(enB, speedRotateRight);
}

void turnRight() {
  // To turn right: Run Left Motor, Stop/Reverse Right Motor
  
  // Motor A Forward
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  ledcWrite(enA, speedRotateLeft);

  // Motor B Stop
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  ledcWrite(enB, 0);
}

void stopMotors() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  ledcWrite(enA, 0);
  ledcWrite(enB, 0);
}