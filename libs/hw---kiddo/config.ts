// kidDo handheld, mk3 (RP2350B). The board is fixed, so the configuration is compiled in (no CF2 config block).
// Buttons are not GPIOs, kiddo.cpp reads them from the IO MCU. The IO MCU, the audio codec and the sensors are on I2C0
// (GPIO 0/1), which belongs to kidDo's drivers (codal-kiddo), so no PIN_SDA / PIN_SCL either.
namespace config {
    // MakeCode Arcade screen size; the 320x240 display shows it doubled (screen---kiddo)
    export const DISPLAY_WIDTH = 160;
    export const DISPLAY_HEIGHT = 120;
}
