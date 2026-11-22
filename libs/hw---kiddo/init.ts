namespace kiddo {
    /**
     * Starts the kidDo board support (IO MCU polling, button mapping, backlight). On the device this runs the C++
     * implementation in kiddo.cpp; the body below is what the simulator runs, which has no kidDo hardware.
     */
    //% shim=kiddo::init
    export function init(): void {
        return
    }
}

kiddo.init();
