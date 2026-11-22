// Auto-generated. Do not edit.


    /** Client for the kidDo IO MCU (buttons, backlight, button RGB LEDs, rumbler, power management) under CODAL.
    Ported from the kidDo SDK (sdk/backend/mk3/mk3.cpp, the IO MCU protocol in sdk/backend/mk3/avr/src/) to plain
    CODAL so that MakeCode Arcade can use it. MIT licensed, see the kidDo repository.
    The IO MCU has no interrupt line to the RP2350, so a fiber polls its state every few milliseconds and also sends
    the queued commands. The IO MCU buffers a single command and NACKs further writes until its main loop has
    processed it, so commands are queued and retried; a NACK just means "busy". All IO MCU traffic therefore goes
    through the polling fiber.
    Power off: a long press of the home button (or a critically low battery) is detected by the IO MCU itself, which
    raises the power off request in its state and starts a short timeout. The client acknowledges the request at once
    (PowerOffAck, which gives the RP2350 time to shut down gracefully, e.g. to save settings) and calls the power off
    callback, which must eventually call powerOff(). Without a callback, the device is powered off immediately.
    Hardware revisions: this implements the mk3 IO MCU (ATtiny3217, I2C address 0x43). The mk4 board has a different
    IO MCU with a different I2C format, but the same ideas (polled state with buttons and power off request, queued
    commands for backlight, LEDs, rumbler and power). Only the parts marked "mk3 I2C protocol" in the implementation
    are expected to change.
     */

declare namespace kiddo_arcade {
}

// Auto-generated. Do not edit. Really.
