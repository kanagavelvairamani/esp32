/*
 * Updated Receiver for 2 Joysticks + Servo Sprayer
 * Your rover code fully preserved
 */

#include <esp_now.h>
#include <WiFi.h>

// ───────────────────────────────────────────
// MOTOR PINS
//Right motor
int enableRightMotor = 22; 
int rightMotorPin1 = 16;
int rightMotorPin2 = 17;

//Left motor
int enableLeftMotor = 23;
int leftMotorPin1 = 18;
int leftMotorPin2 = 19;

#define MAX_MOTOR_SPEED 240
const int PWMFreq = 1000;
const int PWMResolution = 8;
const int rightMotorPWMSpeedChannel = 4;
const int leftMotorPWMSpeedChannel  = 5;

#define SIGNAL_TIMEOUT 1000
unsigned long lastRecvTime = 0;

// ───────────────────────────────────────────
// SERVO SPRAYER PIN
const int servoPin = 14;

// ───────────────────────────────────────────
// RECEIVED DATA STRUCT (UPDATED)
typedef struct PacketData {
  byte x1Value;
  byte y1Value;
  byte x2Value;
  byte y2Value;
  byte sw1Pressed;
  byte sw2Pressed;
} PacketData;

PacketData receiverData;

bool throttleAndSteeringMode = false;
bool sprayerActive = false;

// ───────────────────────────────────────────
// SERVO CONTROL (WORKING CODE FROM YOU)
void setServoAngle(int angle)
{
  int minPulse = 500;
  int maxPulse = 2500;
  int pulse = map(angle, 0, 180, minPulse, maxPulse);
  int duty = (pulse * 65535) / 20000;
  ledcWrite(0, duty);
}

// ───────────────────────────────────────────
// CALLBACK
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len)
{
  if (len == 0) return;

  memcpy(&receiverData, incomingData, sizeof(receiverData));
  Serial.print("Bytes received: ");
  Serial.println(len);

  Serial.print("J1: ");
  Serial.print(receiverData.x1Value);
  Serial.print("  ");
  Serial.println(receiverData.y1Value);

  Serial.print("J2: ");
  Serial.print(receiverData.x2Value);
  Serial.print("  ");
  Serial.println(receiverData.y2Value);

  Serial.print("Switches: ");
  Serial.print(receiverData.sw1Pressed);
  Serial.print(" ");
  Serial.println(receiverData.sw2Pressed);

  // Toggle mode with any switch
  if (receiverData.sw1Pressed || receiverData.sw2Pressed)
    throttleAndSteeringMode = !throttleAndSteeringMode;

  // ───────────────────────────────────────────
  // SPRAYER CONTROL (Joystick 2 Y-axis)
  int sprayerAngle = map(receiverData.y2Value, 0, 254, 0, 90);
  setServoAngle(sprayerAngle);

  // NOTE: If you want sprayer ON/OFF toggle instead, tell me
  // ───────────────────────────────────────────

  // MOVEMENT CONTROL
  if (throttleAndSteeringMode)
    throttleAndSteeringMovements();
  else
    simpleMovements();

  lastRecvTime = millis();
}

// ───────────────────────────────────────────
// SIMPLE MOVEMENTS (NO CHANGE)
void simpleMovements()
{
  if (receiverData.y1Value <= 75)
    rotateMotor(MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);
  else if (receiverData.y1Value >= 178)
    rotateMotor(-MAX_MOTOR_SPEED, -MAX_MOTOR_SPEED);
  else if (receiverData.x1Value >= 172)
    rotateMotor(MAX_MOTOR_SPEED, -MAX_MOTOR_SPEED);
  else if (receiverData.x1Value <= 75)
    rotateMotor(-MAX_MOTOR_SPEED, MAX_MOTOR_SPEED);
  else
    rotateMotor(0, 0);
}

// ───────────────────────────────────────────
// THROTTLE + STEERING MODE
void throttleAndSteeringMovements()
{
  int throttle = map(receiverData.y1Value, 254, 0, -255, 255);
  int steering = map(receiverData.x1Value, 0, 254, -255, 255);

  int motorDir = (throttle < 0) ? -1 : 1;

  int rightMotorSpeed = abs(throttle) - steering;
  int leftMotorSpeed  = abs(throttle) + steering;

  rightMotorSpeed = constrain(rightMotorSpeed, 0, 255);
  leftMotorSpeed  = constrain(leftMotorSpeed, 0, 255);

  rotateMotor(rightMotorSpeed * motorDir, leftMotorSpeed * motorDir);
}

// ───────────────────────────────────────────
// MOTOR ROTATION FUNCTION (NO CHANGE)
void rotateMotor(int rightMotorSpeed, int leftMotorSpeed)
{
  // Right motor direction
  if (rightMotorSpeed < 0) {
    digitalWrite(rightMotorPin1, LOW);
    digitalWrite(rightMotorPin2, HIGH);
  }
  else if (rightMotorSpeed > 0) {
    digitalWrite(rightMotorPin1, HIGH);
    digitalWrite(rightMotorPin2, LOW);
  }
  else {
    digitalWrite(rightMotorPin1, LOW);
    digitalWrite(rightMotorPin2, LOW);
  }

  // Left motor direction
  if (leftMotorSpeed < 0) {
    digitalWrite(leftMotorPin1, LOW);
    digitalWrite(leftMotorPin2, HIGH);
  }
  else if (leftMotorSpeed > 0) {
    digitalWrite(leftMotorPin1, HIGH);
    digitalWrite(leftMotorPin2, LOW);
  }
  else {
    digitalWrite(leftMotorPin1, LOW);
    digitalWrite(leftMotorPin2, LOW);
  }

  ledcWrite(rightMotorPWMSpeedChannel, abs(rightMotorSpeed));
  ledcWrite(leftMotorPWMSpeedChannel, abs(leftMotorSpeed));
}

// ───────────────────────────────────────────
// SETUP PINS
void setUpPinModes()
{
  pinMode(enableRightMotor, OUTPUT);
  pinMode(rightMotorPin1, OUTPUT);
  pinMode(rightMotorPin2, OUTPUT);

  pinMode(enableLeftMotor, OUTPUT);
  pinMode(leftMotorPin1, OUTPUT);
  pinMode(leftMotorPin2, OUTPUT);

  // Motor PWM
  ledcSetup(rightMotorPWMSpeedChannel, PWMFreq, PWMResolution);
  ledcSetup(leftMotorPWMSpeedChannel, PWMFreq, PWMResolution);
  ledcAttachPin(enableRightMotor, rightMotorPWMSpeedChannel);
  ledcAttachPin(enableLeftMotor, leftMotorPWMSpeedChannel);

  rotateMotor(0, 0);

  // Servo control channel 0
  ledcSetup(0, 50, 16);
  ledcAttachPin(servoPin, 0);
}

// ───────────────────────────────────────────
// SETUP
void setup() 
{
  setUpPinModes();

  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed!");
    return;
  }

  esp_now_register_recv_cb(OnDataRecv);
}

// ───────────────────────────────────────────
// LOOP
void loop()
{
  if (millis() - lastRecvTime > SIGNAL_TIMEOUT)
    rotateMotor(0, 0);
}
