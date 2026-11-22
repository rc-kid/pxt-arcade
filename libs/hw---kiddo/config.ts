// kidDo handheld, mk3 (RP2350B). The board is fixed, so the configuration is compiled in (no CF2 config block).
// Buttons are not GPIOs: they are read from the IO MCU over I2C by kiddo.cpp, so no PIN_BTN_* is set.
namespace config {
    // MakeCode Arcade screen size; the 320x240 display shows it doubled (screen---kiddo)
    export const DISPLAY_WIDTH = 160;
    export const DISPLAY_HEIGHT = 120;

    // I2C bus with the IO MCU (0x43), the audio codec (0x1a) and the accelerometer
    export const PIN_SDA = 0;
    export const PIN_SCL = 1;
}
