// Auto-generated. Do not edit.


    /** MakeCode Arcade sound output for kidDo mk3: I2S to the NAU88C22 audio codec, under CODAL.
    Ported from the kidDo SDK (sdk/backend/mk3/audio/codec.h, the audio part of sdk/backend/mk3/mk3.cpp) to plain
    CODAL / pico-sdk 2.x. MIT licensed, see the kidDo repository.
    The class is a CODAL DataSink built like codal-rp2040's RP2040PWM (the RP2040 Arcade sound output): two DMA channels
    in ping-pong feed the I2S PIO program and every time one of them finishes, the next block is pulled from the
    upstream DataSource. The expected sample format is MakeCode's mixer output (pxt-common-packages libs/mixer,
    WSynthesizer::pull()): blocks of 256 mono samples, 16 bits each, 10-bit unsigned (offset 512). Samples are
    converted to signed 16-bit and duplicated to both channels. An empty buffer means silence.
    Resources: pio1 (2 state machines: MCLK and I2S, GPIO base 0 since the I2S pins are GPIO 4..8), 2 DMA channels
    with CODAL's low priority DMA IRQ (DMA_SetChannelCallback_lowpri), the codec on the shared I2C bus (address 0x1a).
    mk3 headphone detection does not work (hardware bug), so the output is hardwired to the headphones and the speaker
    is kept off: the codec's jack detection is disabled and the speaker drivers are never powered.
     */

declare namespace kiddo_arcade {
}

// Auto-generated. Do not edit. Really.
