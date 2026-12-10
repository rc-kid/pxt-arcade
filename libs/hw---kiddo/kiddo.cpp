#include "pxt.h"

#include "kiddo_codal.h"

// kidDo handheld board support, on top of kidDo's own drivers (the codal-kiddo CODAL library, see kiddo_codal.h). The
// kidDo buttons in MakeCode Arcade:
//
// - D-pad, A, B: the Arcade buttons; Start: Menu
// - Vol+ / Vol-: headphone volume
// - long press of Home: power off (the IO MCU asks for it, codal-kiddo acknowledges and powers off)
//
// The bootloader is kidDo's own: power on with Home + Vol- (debug mode), then Vol- reboots into the USB bootloader.
// The IO MCU does that by itself, so it works also from the panic screen or a hung game.

namespace pxt {
// screen---kiddo
void setScreenBrightness(int level);

// kidDo's USB names (shown e.g. in the browser's device chooser), instead of the chip's: core/usb.cpp sets them from
// the model in UF2_INFO_TXT ("Raspberry Pi RP2350 (app)"), then calls this board hook before USB starts
void platform_usb_init() {
    static const char *names[3];
    names[0] = "kidDo";                             // manufacturer
    names[1] = "kidDo (Makecode Arcade Cartridge)"; // product
    names[2] = usb.stringDescriptors[2];            // serial number, as core/usb.cpp made it
    usb.stringDescriptors = names;
}
} // namespace pxt

namespace kiddo {

// backlight until the game or the system menu sets one, 0 .. 100
static const int DEFAULT_BRIGHTNESS = 60;
// headphone volume (codec range 0 .. 15)
static const int DEFAULT_VOLUME = 10;
static const int BUTTONS_POLL_MS = 10;

// Arcade button ids (game/controllerbutton.ts)
struct KeyMapping {
    uint32_t button;
    int arcadeKey;
};

static const KeyMapping keyMap[] = {
    {kiddo_codal::BTN_LEFT, 1}, {kiddo_codal::BTN_UP, 2}, {kiddo_codal::BTN_RIGHT, 3}, {kiddo_codal::BTN_DOWN, 4},
    {kiddo_codal::BTN_A, 5},    {kiddo_codal::BTN_B, 6},  {kiddo_codal::BTN_START, 7},
};

static bool initialized = false;
static int volume = DEFAULT_VOLUME;

static void onButtons(uint32_t pressed, uint32_t released) {
    // the same events as the button multiplexer in core/pinsDigital.cpp
    for (auto const &k : keyMap) {
        if ((pressed | released) & k.button) {
            int ev = (pressed & k.button) ? PXT_INTERNAL_KEY_DOWN : PXT_INTERNAL_KEY_UP;
            Event(ev, k.arcadeKey);
            Event(ev, 0); // any key
        }
    }
    if ((pressed & kiddo_codal::BTN_VOLUME_UP) && volume < 15)
        kiddo_codal::audio::setVolumeHeadphones(++volume);
    if ((pressed & kiddo_codal::BTN_VOLUME_DOWN) && volume > 0)
        kiddo_codal::audio::setVolumeHeadphones(--volume);
}

static void buttonsFiber() {
    uint32_t last = 0;
    while (true) {
        uint32_t state = kiddo_codal::buttons();
        if (state != last) {
            onButtons(state & ~last, last & ~state);
            last = state;
        }
        fiber_sleep(BUTTONS_POLL_MS);
    }
}

// Starts the kidDo board support. Exposed to TypeScript in init.ts, which also provides the (empty) simulator version.
//% expose
void init() {
    if (initialized)
        return;
    initialized = true;
    kiddo_codal::initialize();
    // through the screen package, which starts the display, so that a panic from here on shows the panic screen
    pxt::setScreenBrightness(DEFAULT_BRIGHTNESS);
    kiddo_codal::audio::setVolumeHeadphones(volume);
    create_fiber(buttonsFiber);
}

} // namespace kiddo
