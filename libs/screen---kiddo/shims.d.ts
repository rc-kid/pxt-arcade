// Auto-generated. Do not edit.


    /** MakeCode Arcade screen driver for the kidDo mk3 display (ST7789, 320x240, 16-bit MCU interface on PIO).
    Ported from the kidDo SDK (sdk/backend/mk3/screen/ST7789.*) to plain pico-sdk 2.x so that it runs under CODAL.
    MIT licensed, see the kidDo repository.
    The driver takes frames in MakeCode Arcade's native screen format, i.e. a 160x120 image with 4 bits per pixel,
    stored column by column (60 bytes per column, low nibble = upper pixel), and a 16 entry RGB888 palette. Each frame
    is converted through a 256 entry lookup table (one image byte = two pixels -> one 32-bit word with two RGB565
    pixels) and streamed to the display with DMA:
    - the display is in column-first mode (MADCTL 0, the kidDo SDK's default), so consecutive pixels fill a landscape
    column of 240 pixels top to bottom, columns going from the right edge (x = 319) to the left (x = 0)
    - the PIO program writes every pixel twice (vertical doubling)
    - every converted column is sent twice (horizontal doubling)
    The column order is described by a fixed list of DMA control blocks, which a second DMA channel feeds to the data
    channel, so a whole frame is sent without any interrupts.
    The display stays in the RAMWR (memory write) command forever, every frame is exactly 320 * 240 pixels so the
    display's write pointer wraps back to the start of the window after each frame.
     */

declare namespace kiddo_arcade {
}


declare interface Image {
    /**
     * Get the width of the image
     */
    //% property shim=ImageMethods::width
    width: int32;

    /**
     * Get the height of the image
     */
    //% property shim=ImageMethods::height
    height: int32;

    /**
     * True if the image is monochromatic (black and white)
     */
    //% property shim=ImageMethods::isMono
    isMono: boolean;

    /**
     * Sets all pixels in the current image from the other image, which has to be of the same size and
     * bpp.
     */
    //% shim=ImageMethods::copyFrom
    copyFrom(from: Image): void;

    /**
     * Set pixel color
     */
    //% shim=ImageMethods::setPixel
    setPixel(x: int32, y: int32, c: int32): void;

    /**
     * Get a pixel color
     */
    //% shim=ImageMethods::getPixel
    getPixel(x: int32, y: int32): int32;

    /**
     * Fill entire image with a given color
     */
    //% shim=ImageMethods::fill
    fill(c: int32): void;

    /**
     * Copy row(s) of pixel from image to buffer (8 bit per pixel).
     */
    //% shim=ImageMethods::getRows
    getRows(x: int32, dst: Buffer): void;

    /**
     * Copy row(s) of pixel from buffer to image.
     */
    //% shim=ImageMethods::setRows
    setRows(x: int32, src: Buffer): void;

    /**
     * Return a copy of the current image
     */
    //% shim=ImageMethods::clone
    clone(): Image;

    /**
     * Flips (mirrors) pixels horizontally in the current image
     */
    //% shim=ImageMethods::flipX
    flipX(): void;

    /**
     * Flips (mirrors) pixels vertically in the current image
     */
    //% shim=ImageMethods::flipY
    flipY(): void;

    /**
     * Returns a transposed image (with X/Y swapped)
     */
    //% shim=ImageMethods::transposed
    transposed(): Image;

    /**
     * Every pixel in image is moved by (dx,dy)
     */
    //% shim=ImageMethods::scroll
    scroll(dx: int32, dy: int32): void;

    /**
     * Stretches the image horizontally by 100%
     */
    //% shim=ImageMethods::doubledX
    doubledX(): Image;

    /**
     * Stretches the image vertically by 100%
     */
    //% shim=ImageMethods::doubledY
    doubledY(): Image;

    /**
     * Replaces one color in an image with another
     */
    //% shim=ImageMethods::replace
    replace(from: int32, to: int32): void;

    /**
     * Stretches the image in both directions by 100%
     */
    //% shim=ImageMethods::doubled
    doubled(): Image;

    /**
     * Draw given image on the current image
     */
    //% shim=ImageMethods::drawImage
    drawImage(from: Image, x: int32, y: int32): void;

    /**
     * Draw given image with transparent background on the current image
     */
    //% shim=ImageMethods::drawTransparentImage
    drawTransparentImage(from: Image, x: int32, y: int32): void;

    /**
     * Check if the current image "collides" with another
     */
    //% shim=ImageMethods::overlapsWith
    overlapsWith(other: Image, x: int32, y: int32): boolean;
}
declare namespace image {

    /**
     * Create new empty (transparent) image
     */
    //% shim=image::create
    function create(width: int32, height: int32): Image;

    /**
     * Create new image with given content
     */
    //% shim=image::ofBuffer
    function ofBuffer(buf: Buffer): Image;

    /**
     * Double the size of an icon
     */
    //% shim=image::doubledIcon
    function doubledIcon(icon: Buffer): Buffer;
}

// Auto-generated. Do not edit. Really.
