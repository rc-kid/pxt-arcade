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
#pragma once

#include <cstdint>

#include "I2C.h"

namespace kiddo_arcade {

    class KiddoIoMcu {
    public:

        /** Button bits as returned by buttons(). (Constants rather than an enum: MakeCode exposes C++ enums found in
            packages to TypeScript.)
         */
        static constexpr uint16_t Left = 1 << 0;
        static constexpr uint16_t Right = 1 << 1;
        static constexpr uint16_t Up = 1 << 2;
        static constexpr uint16_t Down = 1 << 3;
        static constexpr uint16_t A = 1 << 4;
        static constexpr uint16_t B = 1 << 5;
        static constexpr uint16_t Select = 1 << 6;
        static constexpr uint16_t Start = 1 << 7;
        static constexpr uint16_t Home = 1 << 8;
        static constexpr uint16_t VolumeUp = 1 << 9;
        static constexpr uint16_t VolumeDown = 1 << 10;

        static constexpr uint16_t ALL_BUTTONS = 0x07ff;

        /** Called from the polling fiber when the buttons change. pressed and released are the buttons that changed,
            state are all buttons currently down.
         */
        using ButtonCallback = void (*)(uint16_t pressed, uint16_t released, uint16_t state);

        /** Called from the polling fiber when the IO MCU requests a power off (the request has already been
            acknowledged). Must eventually call powerOff().
         */
        using PowerOffCallback = void (*)();

        explicit KiddoIoMcu(codal::I2C & i2c) : i2c_{i2c} {}

        /** Starts the polling fiber. */
        void start(uint32_t pollIntervalMs = 10);

        void onButtons(ButtonCallback cb) { buttonCallback_ = cb; }
        void onPowerOffRequest(PowerOffCallback cb) { powerOffCallback_ = cb; }

        /** Buttons currently down (Button bits). */
        uint16_t buttons() const { return buttons_; }

        /** True if the device is charging. */
        bool charging() const { return charging_; }

        /** Supply voltage in 100mV units (i.e. volts * 10, 0 if unknown). Battery voltage, or 50 when on USB power. */
        uint32_t vcc() const { return vcc_; }

        /** \name Commands

            Commands are queued and sent by the polling fiber, so they can be called from any fiber and return
            immediately. If the queue is full, the command is dropped.
         */
        //@{

        /** Display backlight brightness, 0 (off) .. 255. The backlight is off until this is sent. */
        void setBrightness(uint8_t value);

        /** Sets all button RGB LEDs to the given color, 0 .. 255 per channel. */
        void setButtonColor(uint8_t r, uint8_t g, uint8_t b);

        /** Turns the button RGB LEDs off. */
        void buttonLedsOff();

        /** Rumbler effect. Strength 0 .. 255, on and off times in IO MCU ticks, cycles is the number of repetitions. */
        void rumble(uint8_t strength, uint8_t timeOn, uint8_t timeOff = 0, uint8_t cycles = 1);

        /** Powers the device off. The command is re-sent periodically until the IO MCU cuts the power. */
        void powerOff();

        /** Reboots the RP2350 into its USB bootloader (BOOTSEL), where a new UF2 can be copied. */
        void rebootToBootloader();

        //@}

    private:

        static constexpr unsigned QUEUE_SIZE = 8;
        static constexpr unsigned MAX_COMMAND_SIZE = 8;

        struct Command {
            uint8_t size;
            uint8_t data[MAX_COMMAND_SIZE];
        };

        static void pollFiber(void * self);
        void poll();
        bool enqueue(uint8_t const * data, unsigned size);
        bool sendQueued();
        bool readState();
        bool sendCommand(uint8_t const * data, unsigned size);

        codal::I2C & i2c_;
        uint32_t pollIntervalMs_ = 10;
        ButtonCallback buttonCallback_ = nullptr;
        PowerOffCallback powerOffCallback_ = nullptr;

        volatile uint16_t buttons_ = 0;
        volatile bool charging_ = false;
        volatile uint32_t vcc_ = 0;

        // power off requested by the IO MCU and acknowledged, waiting for powerOff()
        bool powerOffRequested_ = false;
        // powerOff() or rebootToBootloader() called, the command is re-sent until it takes effect
        uint8_t finalCommand_ = 0;
        uint32_t finalCommandTicks_ = 0;

        Command queue_[QUEUE_SIZE];
        unsigned queueHead_ = 0;
        unsigned queueSize_ = 0;

    }; // kiddo_arcade::KiddoIoMcu

} // namespace kiddo_arcade
