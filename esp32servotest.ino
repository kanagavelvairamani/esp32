const int servoPin = 14;

void setup() {
  // 50Hz: period = 20ms → 20000us
  ledcSetup(0, 50, 16);  // channel 0, 50Hz, 16-bit resolution
  ledcAttachPin(servoPin, 0);
}

void loop() {
  // Move servo to 0°
  setServoAngle(0);
  delay(1000);

  // Move servo to 90°
  setServoAngle(90);
  delay(1000);

  // Move servo to 180°
 // setServoAngle(180);
  //delay(1000);
}

void setServoAngle(int angle) {
  int minPulse = 500;   // us (MG995)
  int maxPulse = 2500;  // us (MG995)
  int pulse = map(angle, 0, 180, minPulse, maxPulse);

  int duty = (pulse * 65535) / 20000;  // convert µs → 16-bit duty cycle
  ledcWrite(0, duty);
}
