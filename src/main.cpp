#include <Arduino.h>
#include "STM32_CAN.h"

#define LED_PIN PC13

// DEF untuk PA11 (RX) & PA12 (TX)
STM32_CAN Can1(CAN1, DEF);

static CAN_message_t CAN_RX_msg;

unsigned long ledOffTime = 0;
bool ledActive = false;

struct C620Feedback {
  uint16_t angle;       // 0 - 8191
  int16_t  rpm;         // Kecepatan (RPM)
  int16_t  current_raw; // Nilai arus torsi mentah
  uint8_t  temp_c;      // Suhu (°C)
};

C620Feedback motorFeedback;

void triggerLedBlink100ms() {
  digitalWrite(LED_PIN, LOW); // PC13 active-low
  ledOffTime = millis() + 100;
  ledActive = true;
}

void updateLedState() {
  if (ledActive && (long)(millis() - ledOffTime) >= 0) {
    digitalWrite(LED_PIN, HIGH);
    ledActive = false;
  }
}

void parseC620Feedback(const CAN_message_t &msg, C620Feedback &out) {
  if (msg.len < 8) return;
  out.angle       = (uint16_t)((msg.buf[0] << 8) | msg.buf[1]);
  out.rpm         = (int16_t)((msg.buf[2] << 8) | msg.buf[3]);
  out.current_raw = (int16_t)((msg.buf[4] << 8) | msg.buf[5]);
  out.temp_c      = msg.buf[6];
}

void receiveCanMessage() {
  if (Can1.read(CAN_RX_msg)) {
    triggerLedBlink100ms();

    if (CAN_RX_msg.id == 0x201 && CAN_RX_msg.len >= 8) {
      parseC620Feedback(CAN_RX_msg, motorFeedback);
      float angleDeg = (motorFeedback.angle / 8191.0f) * 360.0f;

      Serial.print("[C620 ID1] Angle: ");
      Serial.print(motorFeedback.angle);
      Serial.print(" (");
      Serial.print(angleDeg, 1);
      Serial.print(" deg) | RPM: ");
      Serial.print(motorFeedback.rpm);
      Serial.print(" | CurRaw: ");
      Serial.print(motorFeedback.current_raw);
      Serial.print(" | Temp: ");
      Serial.print(motorFeedback.temp_c);
      Serial.println(" C");
    }
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // Matikan LED di awal

  Serial.begin(115200);
  delay(1000);
  Serial.println("1. Mulai setup");

  Can1.enableLoopBack(false);
  Can1.begin();
  Can1.setBaudRate(1000000);
}

void loop() {
  updateLedState();
  receiveCanMessage();

  static unsigned long last = 0;
  if (millis() - last > 1000) {
    last = millis();
    Serial.print("ESR=0x"); Serial.print(CAN1->ESR, HEX);
    Serial.print(" TEC="); Serial.print((CAN1->ESR >> 16) & 0xFF);
    Serial.print(" REC="); Serial.print((CAN1->ESR >> 24) & 0xFF);
    Serial.print(" LEC="); Serial.println(CAN1->ESR & 0x7);
  }
}