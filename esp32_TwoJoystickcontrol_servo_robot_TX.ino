/*
 * Updated: 2 Joysticks + 2 Buttons
 * Tested base code: 03/12/2025
 */

#include <esp_now.h>
#include <WiFi.h>

// ───────────────────────────────────────────
// JOYSTICK 1
#define X1_AXIS_PIN 32
#define Y1_AXIS_PIN 33
#define SW1_PIN     25

// JOYSTICK 2
#define X2_AXIS_PIN 34
#define Y2_AXIS_PIN 35
#define SW2_PIN     26
// ───────────────────────────────────────────

// RECEIVER MAC ADDRESS
uint8_t receiverMacAddress[] = {0xD4,0x8A,0xFC,0x9D,0x81,0x5C};

// Data packet including 2 joysticks
typedef struct PacketData {
  byte x1Value;
  byte y1Value;
  byte x2Value;
  byte y2Value;
  byte sw1Pressed;
  byte sw2Pressed;
} PacketData;

PacketData data;
esp_now_peer_info_t peerInfo;


// ───────────────────────────────────────────
// MAP + DEADZONE FUNCTION (same as your original)
int mapAndAdjustJoystickDeadBandValues(int value, bool reverse)
{
  if (value >= 2200)
    value = map(value, 2200, 4095, 127, 254);
  else if (value <= 1800)
    value = map(value, 1800, 0, 127, 0);
  else
    value = 127;

  if (reverse)
    value = 254 - value;

  return value;
}
// ───────────────────────────────────────────


// CALLBACK
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAILED");
}


void setup()
{
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  // ESP-NOW initialization
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  } else {
    Serial.println("ESP-NOW Initialized");
  }

  esp_now_register_send_cb(OnDataSent);

  // Add peer
  memcpy(peerInfo.peer_addr, receiverMacAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Add Peer Failed");
  } else {
    Serial.println("Peer Added");
  }

  // Pins
  pinMode(SW1_PIN, INPUT_PULLUP);
  pinMode(SW2_PIN, INPUT_PULLUP);
}


void loop()
{
  // READ JOYSTICK 1
  data.x1Value = mapAndAdjustJoystickDeadBandValues(analogRead(X1_AXIS_PIN), false);
  data.y1Value = mapAndAdjustJoystickDeadBandValues(analogRead(Y1_AXIS_PIN), false);

  // READ JOYSTICK 2
  data.x2Value = mapAndAdjustJoystickDeadBandValues(analogRead(X2_AXIS_PIN), false);
  data.y2Value = mapAndAdjustJoystickDeadBandValues(analogRead(Y2_AXIS_PIN), false);

  // BUTTON STATES
  data.sw1Pressed = (digitalRead(SW1_PIN) == LOW) ? 1 : 0;
  data.sw2Pressed = (digitalRead(SW2_PIN) == LOW) ? 1 : 0;

  // SEND PACKET
  esp_err_t result = esp_now_send(receiverMacAddress, (uint8_t *)&data, sizeof(data));

  if (result == ESP_OK)
    Serial.println("Data Sent");
  else
    Serial.println("Send Error");

  delay(50);
}
