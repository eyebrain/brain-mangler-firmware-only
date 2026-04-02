#pragma once

// Brain Mangler protocol skeleton.
// Keep packet formats compact and deterministic for UART.

#include <stdint.h>

enum MsgType : uint8_t {
    MSG_PING = 0x01,
    MSG_ACK = 0x02,

    MSG_HW_STATE = 0x10,        // Teensy -> PC
    MSG_MNGL_STATE = 0x11,      // PC -> Daisy config state
    MSG_MNGL_REC_CMD = 0x12,    // PC -> Daisy record start/stop/reset
    MSG_MNGL_TELEM = 0x13,      // Daisy -> PC telemetry (flags/fill/wave)
};

struct __attribute__((packed)) HwState {
    uint8_t msgType;   // MSG_HW_STATE
    uint16_t pot1;     // 0..1023
    uint16_t pot2;     // 0..1023
    uint16_t pot3;     // 0..1023
    uint16_t joyX;     // 0..1023
    uint16_t joyY;     // 0..1023
    int8_t encDelta;   // signed ticks since last packet
    uint8_t buttons;   // bit0=encoder button pressed
};

struct __attribute__((packed)) MnglRecCmd {
    uint8_t msgType;   // MSG_MNGL_REC_CMD
    uint8_t cmd;       // 0=stop, 1=start, 2=reset
    uint8_t reserved0;
    uint8_t reserved1;
};

struct __attribute__((packed)) MnglTelem {
    uint8_t msgType;   // MSG_MNGL_TELEM
    uint8_t flags;     // bit0=recording, bit1=buffer_valid
    uint8_t fill;      // 0..255
    uint8_t knob1;     // 0..255 Daisy K1
    uint8_t knob2;     // 0..255 Daisy K2
    uint8_t knob3;     // 0..255 Daisy K3
    uint8_t knob4;     // 0..255 Daisy K4
    int8_t wave[48];   // downsampled preview
};
