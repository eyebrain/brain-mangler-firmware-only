#include "daisy_patch.h"
#include "daisysp.h"
#include "eb_protocol.h"

using namespace daisy;
using namespace daisysp;

DaisyPatch patch;
UartHandler uart;

// Minimal mangler skeleton state
static bool gRecording = false;
static float gFill = 0.0f;
static uint32_t gLastTelemMs = 0;

static uint8_t ClampToByte(float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    return static_cast<uint8_t>(v * 255.0f);
}

static void InitUart() {
    UartHandler::Config cfg;
    cfg.periph = UartHandler::Config::Peripheral::USART_1;
    cfg.mode = UartHandler::Config::Mode::TX_RX;
    cfg.baudrate = 1000000;
    cfg.pin_config.tx = Pin(PORTB, 6);
    cfg.pin_config.rx = Pin(PORTB, 7);
    uart.Init(cfg);
}

static void SendTelem() {
    patch.ProcessAnalogControls();
    MnglTelem telem{};
    telem.msgType = MSG_MNGL_TELEM;
    telem.flags = gRecording ? 0x01 : 0x00;
    telem.fill = static_cast<uint8_t>(gFill * 255.0f);
    telem.knob1 = ClampToByte(patch.controls[0].Value());
    telem.knob2 = ClampToByte(patch.controls[1].Value());
    telem.knob3 = ClampToByte(patch.controls[2].Value());
    telem.knob4 = ClampToByte(patch.controls[3].Value());
    for (size_t i = 0; i < 48; ++i) {
        telem.wave[i] = 0;
    }
    uart.PollTx(reinterpret_cast<uint8_t*>(&telem), sizeof(telem), 2);
}

static void AudioCallback(AudioHandle::InputBuffer in,
                          AudioHandle::OutputBuffer out,
                          size_t size) {
    for (size_t i = 0; i < size; ++i) {
        float l = in[0][i];
        float r = in[1][i];

        // TODO: implement circular record buffer + granular mangler path
        float yL = l;
        float yR = r;

        out[0][i] = yL;
        out[1][i] = yR;
    }
}

int main(void) {
    patch.Init();
    InitUart();
    patch.StartAdc();
    patch.StartAudio(AudioCallback);

    while (1) {
        // TODO: parse UART frames from Teensy and apply state/record commands
        const uint32_t now = System::GetNow();
        if ((now - gLastTelemMs) >= 12) {
            gLastTelemMs = now;
            SendTelem();
        }
        System::Delay(1);
    }
}
