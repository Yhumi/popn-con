#include <stdio.h>

#include "pico/stdio.h"
#include "pico/stdlib.h"
#include "bsp/board.h"
#include "pico/multicore.h"
#include "pico/bootrom.h"

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "hardware/structs/ioqspi.h"
#include "hardware/structs/sio.h"

#include "tusb.h"
#include "usb_descriptors.h"

#include "cli.h"
#include "button.h"
#include "led.h"

static void update_pico_led(bool led_on) {
    gpio_put(PICO_DEFAULT_LED_PIN, led_on);
}

static mutex_t core1_io_lock;
static void core1_loop() {
    while (true) {
        if (mutex_try_enter(&core1_io_lock, NULL)) {
            update_pico_led(stdio_usb_connected());

            light_update();

            mutex_exit(&core1_io_lock);
        }

        sleep_ms(1000);
    }
}

struct __attribute__((packed)) {
    uint16_t buttons;
} hid_report = {0};

#define ALL_BUTTON_MASK 0x7fff

void hid_update() {
    static uint64_t last_report = 0;
    uint64_t now = time_us_64();
    if (now - last_report < 1000) {
        return;
    }
    last_report = now;

    uint16_t buttons = button_read();

    hid_report.buttons = buttons;

    if (tud_hid_ready()) {
        tud_hid_n_report(0, REPORT_ID_JOYSTICK, &hid_report, sizeof(hid_report));
    }
}

void core0_loop() {
    uint64_t next_frame = 0;
    while (true) {
        tud_task();

        button_update();
        hid_update();

        cli_run();

        sleep_until(next_frame);
        next_frame += 1001;
    }
}

static void bootsel_mode() {
    uint16_t buttons = button_read();

    if (buttons == 0x600) { //Both service buttons pressed
        sleep_ms(300);
        rom_reset_usb_boot(0, 0);
        return;
    }
}

void pico_led_init() {
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
}

void init() {
    sleep_ms(50);
    set_sys_clock_khz(150000, true);

    board_init();

    tusb_init();
    stdio_init_all();

    mutex_init(&core1_io_lock);

    pico_led_init();
    button_init();
    light_init();

    cli_init();

    bootsel_mode();
}

int main(void) {
    init();
    multicore_launch_core1(core1_loop);
    core0_loop();
    return 0;
}

// Invoked when received GET_REPORT control request
// Application must fill buffer report's content and return its length.
// Return zero will cause the stack to STALL request
uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t report_id,
                               hid_report_type_t report_type, uint8_t *buffer,
                               uint16_t reqlen)
{
    printf("Get from USB %d-%d\n", report_id, report_type);
    return 0;
}

// Invoked when received SET_REPORT control request or
// received data on OUT endpoint ( Report ID = 0, Type = 0 )
void tud_hid_set_report_cb(uint8_t itf, uint8_t report_id,
                           hid_report_type_t report_type, uint8_t const *buffer,
                           uint16_t bufsize)
{
    if (report_id == REPORT_ID_LIGHTS) {
        if (bufsize < 9) {
            return;
        }

        if (bufsize > 12) {
            return;
        }

        for (int i = 0; i < 9; i++) {
            light_set_button(i, buffer[i], true);
        }
    }
}