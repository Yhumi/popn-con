#include <stdio.h>

#include "pico/stdlib.h"

#include "board_defs.h"

#include "button.h"
#include "led.h"

static const uint8_t light_button_map[9] = LED_MAP;
#define LED_GPIO_LEN (sizeof(light_button_map))

void printbits(uint8_t x)
{
    for(int i=sizeof(x)<<3; i; i--)
        putchar('0'+((x>>(i-1))&1));
}

void cli_print_idle() {
    bool connected = stdio_usb_connected();
    if (!connected) {
        return;
    }

    bool* light_buffer = get_light_buffer();

    for (int i = LED_GPIO_LEN - 1; i >= 0; i--) {
        putchar(light_buffer[i] + '0');
    }

    putchar('\n');
}