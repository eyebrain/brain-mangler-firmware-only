#include <Arduino.h>
#include "eb_protocol.h"

// Teensy skeleton for Brain Mangler workspace.
// TODO: wire full scanner + framed bridge exactly like your proven Eyebrain bridge.

static constexpr uint8_t POT_PIN[3] = {21, 26, 25};
static constexpr uint8_t JOY_X_PIN = 27;
static constexpr uint8_t JOY_Y_PIN = 39;
static constexpr uint8_t ENC_A_PIN = 14;
static constexpr uint8_t ENC_B_PIN = 15;
static constexpr uint8_t ENC_BTN_PIN = 41;

static constexpr uint32_t USB_BAUD = 1000000;
static constexpr uint32_t DAISY_BAUD = 1000000;

static constexpr uint32_t HW_SEND_INTERVAL_MS = 10;

static uint32_t gLastHwSendMs = 0;
static int gPrevEncA = 1;
static int gPrevEncB = 1;

static int8_t ReadEncoderDelta() {
    int a = digitalRead(ENC_A_PIN);
    int b = digitalRead(ENC_B_PIN);
    int8_t delta = 0;
    if (a != gPrevEncA) {
        delta = (a == b) ? 1 : -1;
    }
    gPrevEncA = a;
    gPrevEncB = b;
    return delta;
}

static inline uint16_t ReadAdc10(uint8_t pin) {
    int v = analogRead(pin);
    if (v < 0) return 0;
    if (v > 1023) return 1023;
    return static_cast<uint16_t>(v);
}

static void SendHwStatePacket() {
    HwState pkt{};
    pkt.msgType = MSG_HW_STATE;
    pkt.pot1 = ReadAdc10(POT_PIN[0]);
    pkt.pot2 = ReadAdc10(POT_PIN[1]);
    pkt.pot3 = ReadAdc10(POT_PIN[2]);
    pkt.joyX = ReadAdc10(JOY_X_PIN);
    pkt.joyY = ReadAdc10(JOY_Y_PIN);
    pkt.encDelta = ReadEncoderDelta();
    pkt.buttons = (digitalRead(ENC_BTN_PIN) == LOW) ? 0x01 : 0x00;
    Serial.write(reinterpret_cast<const uint8_t*>(&pkt), sizeof(pkt));
}

static void ForwardBytes(HardwareSerial& in, HardwareSerial& out) {
    while (in.available() > 0) {
        out.write(static_cast<uint8_t>(in.read()));
    }
}

void setup() {
    Serial.begin(USB_BAUD);
    Serial1.begin(DAISY_BAUD); // UART bridge to Daisy

    analogReadResolution(10);
    for (int i = 0; i < 3; ++i) pinMode(POT_PIN[i], INPUT);
    pinMode(JOY_X_PIN, INPUT);
    pinMode(JOY_Y_PIN, INPUT);
    pinMode(ENC_A_PIN, INPUT_PULLUP);
    pinMode(ENC_B_PIN, INPUT_PULLUP);
    pinMode(ENC_BTN_PIN, INPUT_PULLUP);

    gPrevEncA = digitalRead(ENC_A_PIN);
    gPrevEncB = digitalRead(ENC_B_PIN);
}

void loop() {
    ForwardBytes(Serial, Serial1);
    ForwardBytes(Serial1, Serial);

    const uint32_t now = millis();
    if ((now - gLastHwSendMs) >= HW_SEND_INTERVAL_MS) {
        gLastHwSendMs = now;
        SendHwStatePacket();
    }
}
