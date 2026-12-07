namespace kiddo {
    /**
     * Starts the kidDo board support (buttons, volume keys, backlight). On the device this runs the C++ in kiddo.cpp;
     * the body below is what the simulator runs, which has no kidDo hardware.
     */
    //% shim=kiddo::init
    export function init(): void {
        return
    }
}

kiddo.init();
