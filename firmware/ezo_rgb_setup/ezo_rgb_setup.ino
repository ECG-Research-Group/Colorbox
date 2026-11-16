// Colorbox development example. SPDX-License-Identifier: MIT
// Target assumption: Arduino UNO R4 WiFi, Wire receive capacity >= 64 bytes.
// Not compiled with the Arduino toolchain or tested on hardware.
#include <Wire.h>
#include <stdlib.h>
#include <string.h>

constexpr uint8_t DEFAULT_RGB_ADDRESS = 112;
constexpr unsigned long RESPONSE_WAIT_MS = 1000;
constexpr uint8_t RESPONSE_BYTES = 64;
uint8_t sensorAddress = DEFAULT_RGB_ADDRESS;

bool sendCommand(const char* command) {
  Wire.beginTransmission(sensorAddress);
  Wire.write(command);
  const uint8_t error = Wire.endTransmission();
  if (error != 0) {
    Serial.print("I2C write error: ");
    Serial.println(error);
    return false;
  }
  return true;
}

void printResponse() {
  const int count = Wire.requestFrom(sensorAddress, RESPONSE_BYTES);
  if (count < 1 || !Wire.available()) {
    Serial.println("ERROR: no response");
    return;
  }
  const int status = Wire.read();
  char payload[RESPONSE_BYTES] = {};
  size_t used = 0;
  bool terminated = false;
  while (Wire.available()) {
    const int value = Wire.read();
    if (value == 0) { terminated = true; break; }
    if (used < sizeof(payload)-1) payload[used++] = char(value);
  }
  while (Wire.available()) Wire.read();
  Serial.print("status=");
  Serial.print(status);
  if (status == 254) {
    Serial.println(" still processing; retry reception");
    return;
  }
  if (status != 1) {
    Serial.println(" ERROR: unsuccessful sensor response");
    return;
  }
  if (!terminated) {
    Serial.println(" ERROR: response truncated or unterminated");
    return;
  }
  Serial.print(" raw=");
  Serial.println(payload);
}

void beginSerialAndBus() {
  Serial.begin(9600);
  const unsigned long started = millis();
  while (!Serial && millis()-started < 3000) {}
  Wire.begin();
}

char command[64] = {};
size_t length = 0;
bool overflow = false;

void scanBus() {
  // Scan ordinary 7-bit device addresses only. Do not send EZO commands
  // to unidentified devices such as an OLED or RTC.
  for (uint8_t address = 8; address < 120; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.print("Responding address: ");
      Serial.println(address);
    }
  }
  Serial.println("Scan complete. Select an address, then send i to identify it.");
}

void handleCommand() {
  if (strcmp(command,"!scan") == 0) { scanBus(); return; }
  if (strcmp(command,"!read") == 0) { printResponse(); return; }
  if (strcmp(command,"!help") == 0) {
    Serial.println("!scan | !read | decimal address 8-119 | EZO command");
    return;
  }
  char* end = nullptr;
  const long address = strtol(command, &end, 10);
  if (end != command && *end == '\0') {
    if (address < 8 || address > 119) {
      Serial.println("ERROR: select an ordinary 7-bit address, 8-119");
    } else {
      sensorAddress = uint8_t(address);
      Serial.print("Selected address: ");
      Serial.println(sensorAddress);
    }
    return;
  }
  if (sendCommand(command)) {
    delay(RESPONSE_WAIT_MS);
    printResponse();
  }
}

void setup() {
  beginSerialAndBus();
  Serial.println("Colorbox EZO-RGB I2C console. Default address: 112");
  Serial.println("Send !help. UART-to-I2C switching must be completed first.");
}

void loop() {
  while (Serial.available()) {
    const char c = char(Serial.read());
    if (c == '\r' || c == '\n') {
      if (overflow) Serial.println("ERROR: command too long; discarded");
      else if (length) { command[length] = '\0'; handleCommand(); }
      length = 0;
      overflow = false;
    } else if (length < sizeof(command)-1 && !overflow) {
      command[length++] = c;
    } else overflow = true;
  }
}
