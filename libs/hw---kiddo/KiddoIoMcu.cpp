#include "KiddoIoMcu.h"

#include <cstring>

#include "CodalFiber.h"
#include "ErrorNo.h"

namespace kiddo_arcade {

    namespace {

        // --- mk3 I2C protocol -----------------------------------------------------------------------------------
        //
        // IO MCU (ATtiny3217) at I2C address 0x43; CODAL uses 8-bit (shifted) addresses. Commands are written as
        // [command id, packed payload] and must have the exact size the IO MCU expects for that id, otherwise they
        // are ignored (sdk/backend/mk3/avr/src/avr-commands.inc, avr-commands.h). A plain read returns the device
        // state, of which the first 4 bytes are (sdk/include/kiddo/device.h, DeviceState):
        //
        //   byte 0: buttons  bit 0 left, 1 right, 2 up, 3 down, 4 A, 5 B, 6 select, 7 start
        //   byte 1: buttons  bit 0 home, 1 volume up, 2 volume down; status bit 4 charging, 5 debug mode
        //   byte 2: interrupts bit 5 wakeup, 6 accelerometer, 7 power off request; cleared by the IO MCU once read
        //   byte 3: supply voltage, (volts * 10) - 245, 0 = unknown
        //
        // The mk4 IO MCU uses a different format; this section and readState() are what changes.

        constexpr uint16_t IOMCU_ADDRESS = 0x43 << 1;
        constexpr unsigned STATE_SIZE = 4;

        constexpr uint8_t CMD_POWER_OFF = 8;
        constexpr uint8_t CMD_POWER_OFF_ACK = 9;
        constexpr uint8_t CMD_BOOTLOADER_RP = 13;
        constexpr uint8_t CMD_SET_BRIGHTNESS = 18;
        constexpr uint8_t CMD_SET_RGB_EFFECT_ALL = 19;
        constexpr uint8_t CMD_SET_RUMBLER_EFFECT = 21;

        constexpr uint8_t RGB_EFFECT_OFF = 0;
        constexpr uint8_t RGB_EFFECT_SOLID = 1;

        constexpr uint8_t STATUS_CHARGING = 1 << 4;
        constexpr uint8_t INTERRUPT_POWER_OFF = 1 << 7;

        // ---------------------------------------------------------------------------------------------------------

        // how many times (1ms apart) a NACKed command is retried within one poll before trying again next poll
        constexpr unsigned SEND_RETRIES = 5;
        // re-send period of the power off and bootloader commands until they take effect
        constexpr uint32_t FINAL_COMMAND_PERIOD_MS = 50;

    } // anonymous namespace

    void KiddoIoMcu::start(uint32_t pollIntervalMs) {
        pollIntervalMs_ = pollIntervalMs;
        codal::create_fiber(pollFiber, this);
    }

    void KiddoIoMcu::setBrightness(uint8_t value) {
        uint8_t cmd[] = { CMD_SET_BRIGHTNESS, value };
        enqueue(cmd, sizeof(cmd));
    }

    void KiddoIoMcu::setButtonColor(uint8_t r, uint8_t g, uint8_t b) {
        // RGBEffect: kind, speed, duration (0 = forever), color in g, r, b order
        uint8_t cmd[] = { CMD_SET_RGB_EFFECT_ALL, RGB_EFFECT_SOLID, 8, 0, g, r, b };
        enqueue(cmd, sizeof(cmd));
    }

    void KiddoIoMcu::buttonLedsOff() {
        uint8_t cmd[] = { CMD_SET_RGB_EFFECT_ALL, RGB_EFFECT_OFF, 0, 0, 0, 0, 0 };
        enqueue(cmd, sizeof(cmd));
    }

    void KiddoIoMcu::rumble(uint8_t strength, uint8_t timeOn, uint8_t timeOff, uint8_t cycles) {
        // RumblerEffect: strength, timeOn, timeOff, cycles
        uint8_t cmd[] = { CMD_SET_RUMBLER_EFFECT, strength, timeOn, timeOff, cycles };
        enqueue(cmd, sizeof(cmd));
    }

    void KiddoIoMcu::powerOff() {
        finalCommand_ = CMD_POWER_OFF;
        finalCommandTicks_ = 0;
    }

    void KiddoIoMcu::rebootToBootloader() {
        finalCommand_ = CMD_BOOTLOADER_RP;
        finalCommandTicks_ = 0;
    }

    void KiddoIoMcu::pollFiber(void * self) {
        static_cast<KiddoIoMcu *>(self)->poll();
    }

    void KiddoIoMcu::poll() {
        while (true) {
            if (finalCommand_ != 0) {
                // powering off or rebooting, keep re-sending the command (the IO MCU may be busy, or the command
                // lost) and nothing else
                if (finalCommandTicks_ == 0)
                    sendCommand(&finalCommand_, 1);
                finalCommandTicks_ += pollIntervalMs_;
                if (finalCommandTicks_ >= FINAL_COMMAND_PERIOD_MS)
                    finalCommandTicks_ = 0;
            } else {
                sendQueued();
                readState();
            }
            codal::fiber_sleep(pollIntervalMs_);
        }
    }

    bool KiddoIoMcu::enqueue(uint8_t const * data, unsigned size) {
        if (queueSize_ == QUEUE_SIZE || size > MAX_COMMAND_SIZE)
            return false;
        Command & c = queue_[(queueHead_ + queueSize_) % QUEUE_SIZE];
        c.size = size;
        memcpy(c.data, data, size);
        ++queueSize_;
        return true;
    }

    bool KiddoIoMcu::sendQueued() {
        while (queueSize_ > 0) {
            Command & c = queue_[queueHead_];
            if (!sendCommand(c.data, c.size))
                return false; // still busy, keep the command for the next poll
            queueHead_ = (queueHead_ + 1) % QUEUE_SIZE;
            --queueSize_;
        }
        return true;
    }

    bool KiddoIoMcu::sendCommand(uint8_t const * data, unsigned size) {
        for (unsigned i = 0; i < SEND_RETRIES; ++i) {
            if (i2c_.write(IOMCU_ADDRESS, const_cast<uint8_t *>(data), size) == DEVICE_OK)
                return true;
            codal::fiber_sleep(1);
        }
        return false;
    }

    bool KiddoIoMcu::readState() {
        uint8_t state[STATE_SIZE];
        if (i2c_.read(IOMCU_ADDRESS, state, STATE_SIZE) != DEVICE_OK)
            return false;
        // mk3 I2C protocol: decode the device state
        uint16_t buttons = (state[0] | (state[1] << 8)) & ALL_BUTTONS;
        charging_ = (state[1] & STATUS_CHARGING) != 0;
        vcc_ = (state[3] == 0) ? 0 : state[3] + 245;
        bool powerOffRequest = (state[2] & INTERRUPT_POWER_OFF) != 0;

        uint16_t changed = buttons ^ buttons_;
        buttons_ = buttons;
        if (changed != 0 && buttonCallback_ != nullptr)
            buttonCallback_(changed & buttons, changed & ~buttons, buttons);

        // the request is cleared by the IO MCU once read, so it is seen exactly once
        if (powerOffRequest && !powerOffRequested_) {
            powerOffRequested_ = true;
            uint8_t ack = CMD_POWER_OFF_ACK;
            sendCommand(&ack, 1);
            if (powerOffCallback_ != nullptr)
                powerOffCallback_();
            else
                powerOff();
        }
        return true;
    }

} // namespace kiddo_arcade
