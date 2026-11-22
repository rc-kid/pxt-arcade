#include "pxt.h"

#include "KiddoAudio.h"
#include "KiddoIoMcu.h"

#include "hardware/i2c.h"
#include "hardware/timer.h"

// kidDo handheld board support: the IO MCU (buttons, backlight, button LEDs, rumbler, power) and the mapping of the
// kidDo buttons to MakeCode Arcade:
//
// - D-pad, A, B: the Arcade buttons; Start: Menu
// - volume up / down: headphone volume
// - Home + Select: reboot into the USB bootloader (BOOTSEL), also from the panic screen
// - long press of Home: power off (detected by the IO MCU)

using kiddo_arcade::KiddoAudio;
using kiddo_arcade::KiddoIoMcu;

namespace kiddo {

static KiddoIoMcu *io = nullptr;

// default backlight until the game or the system menu sets one, 0 .. 100
static constexpr int DEFAULT_BRIGHTNESS = 60;
// headphone volume step for the volume keys (codec range 0 .. 63)
static constexpr int VOLUME_STEP = 4;

// Arcade button ids (game/controllerbutton.ts)
struct KeyMapping {
    uint16_t button;
    int arcadeKey;
};

static const KeyMapping keyMap[] = {
    {KiddoIoMcu::Left, 1},  {KiddoIoMcu::Up, 2}, {KiddoIoMcu::Right, 3}, {KiddoIoMcu::Down, 4},
    {KiddoIoMcu::A, 5},     {KiddoIoMcu::B, 6},  {KiddoIoMcu::Start, 7},
};

static constexpr uint16_t BOOTSEL_COMBO = KiddoIoMcu::Home | KiddoIoMcu::Select;

static void changeVolume(int delta) {
    auto audio = KiddoAudio::instance();
    if (!audio)
        return;
    int v = audio->volume() + delta;
    if (v < 0)
        v = 0;
    audio->setVolume(v > KiddoAudio::MAX_VOLUME ? KiddoAudio::MAX_VOLUME : v);
}

static void onButtons(uint16_t pressed, uint16_t released, uint16_t state) {
    // the same events as the button multiplexer in core/pinsDigital.cpp
    for (auto const &k : keyMap) {
        if ((pressed | released) & k.button) {
            int ev = (pressed & k.button) ? PXT_INTERNAL_KEY_DOWN : PXT_INTERNAL_KEY_UP;
            Event(ev, k.arcadeKey);
            Event(ev, 0); // any key
        }
    }
    if (pressed & KiddoIoMcu::VolumeUp)
        changeVolume(VOLUME_STEP);
    if (pressed & KiddoIoMcu::VolumeDown)
        changeVolume(-VOLUME_STEP);
    if ((pressed & BOOTSEL_COMBO) && (state & BOOTSEL_COMBO) == BOOTSEL_COMBO)
        io->rebootToBootloader();
}

static void onPowerOffRequest() {
    // settings are written to flash immediately, nothing to save
    io->powerOff();
}

// Starts the kidDo board support (IO MCU polling, button mapping, backlight). Exposed to TypeScript in init.ts, which
// also provides the (empty) simulator version.
//% expose
void init() {
    if (io)
        return;
    io = new KiddoIoMcu(*pxt::getI2C(LOOKUP_PIN(SDA), LOOKUP_PIN(SCL)));
    io->onButtons(onButtons);
    io->onPowerOffRequest(onPowerOffRequest);
    io->start();
    io->setBrightness(DEFAULT_BRIGHTNESS * 255 / 100);
}

} // namespace kiddo

// backlight for screen---kiddo, percent 0 .. 100
extern "C" void kiddo_set_backlight(int percent) {
    if (!kiddo::io)
        return;
    if (percent < 0)
        percent = 0;
    if (percent > 100)
        percent = 100;
    kiddo::io->setBrightness(percent * 255 / 100);
}

// Called by the panic screen with interrupts disabled and the scheduler gone: poll the IO MCU directly (mk3 I2C
// protocol, see KiddoIoMcu.cpp) so that Home + Select still reboots into the bootloader. A long press of Home powers
// the device off regardless, the IO MCU does that on its own when the power off request is not acknowledged.
extern "C" void platform_panic(int statusCode) {
    if (!kiddo::io)
        return; // I2C not initialized
    constexpr uint8_t IOMCU_ADDRESS = 0x43;
    constexpr uint8_t CMD_BOOTLOADER_RP = 13;
    while (true) {
        uint8_t state[2];
        if (i2c_read_blocking(i2c0, IOMCU_ADDRESS, state, sizeof(state), false) == sizeof(state)) {
            uint16_t buttons = state[0] | (state[1] << 8);
            if ((buttons & kiddo::BOOTSEL_COMBO) == kiddo::BOOTSEL_COMBO) {
                while (true) {
                    i2c_write_blocking(i2c0, IOMCU_ADDRESS, &CMD_BOOTLOADER_RP, 1, false);
                    busy_wait_ms(50);
                }
            }
        }
        busy_wait_ms(20);
    }
}
