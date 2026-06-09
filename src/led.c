#include "led.h"

#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "hardware/gpio.h" 
#include "hardware/timer.h"
#include "hardware/pwm.h"

#include "board_defs.h"
#include "cli.h"

#define IDLE_TIMEOUT 20*1000*1000 //Don't allow the idle cycle for 20 seconds.

static const uint8_t light_button_map[9] = LED_MAP;
#define LED_GPIO_LEN (sizeof(light_button_map))

static bool light_buffer[9];

bool* get_light_buffer() {
    return light_buffer;
}

bool idle_timeout(bool hid_override) {
    static uint64_t hid_timeout = 0;
    uint64_t now = time_us_64();

    if (hid_override) {
        hid_timeout = now + IDLE_TIMEOUT;
        return false;
    }

    return now < hid_timeout;
}

void light_init() {
    for (int i = 0; i < LED_GPIO_LEN; i++) {
        int8_t gpio = light_button_map[i];
        gpio_init(gpio);
        gpio_set_dir(gpio, GPIO_OUT);

        //Set the light off by default on init
        light_buffer[i] = false;
    }
}

void light_idle_update()
{
    static uint64_t s_lastTime = 0;
    uint64_t timeNow = time_us_64();

    const uint64_t ANIM_UPDATE_INTERVAL_US = 500 * 1000;
    if ( timeNow - s_lastTime < ANIM_UPDATE_INTERVAL_US )
        return;

    enum 
    {
        IDLE_FORWARD, 
        IDLE_REVERSE,
        IDLE_MULTI,

        IDLE_MAX
    };
    
    static int s_idleState = IDLE_FORWARD;
    static int s_idleButtonIdx = 0;

    for ( int i = 0; i < LED_GPIO_LEN; i++ )
    {
        light_set_button( i, false, false );
    }

    const int ANIM_WAIT_BETWEEN_BUTTONS_FRAMES = 4;
    static int s_idleFrameWait = 0;
    if ( s_idleButtonIdx == 0 && s_idleFrameWait++ != ANIM_WAIT_BETWEEN_BUTTONS_FRAMES )
    {
        //cli_print_idle();
        return;
    }
    s_idleFrameWait = 0;

    if ( s_idleState != IDLE_MULTI )
    {
        light_set_button( s_idleState == IDLE_FORWARD ? s_idleButtonIdx : ( LED_GPIO_LEN - 1 ) - s_idleButtonIdx, true, false );
    }
    else
    {
        int leftIdx = LED_GPIO_LEN / 2 - s_idleButtonIdx;
        if ( leftIdx < 0 )
        {
            leftIdx = LED_GPIO_LEN + leftIdx;
        }

        light_set_button( leftIdx, true, false );
        light_set_button( ( LED_GPIO_LEN / 2 + s_idleButtonIdx ) % LED_GPIO_LEN, true, false );
    }

    if ( ++s_idleButtonIdx == LED_GPIO_LEN )
    {
        s_idleState = ( s_idleState + 1 ) % IDLE_MAX;
        s_idleButtonIdx = 0;
    }

    //cli_print_idle();
}

void light_update() {
    static uint64_t last = 0;
    uint64_t now = time_us_64();
    if (now - last < 5000) { // 200Hz
        return;
    }

    light_idle_update();

    for (int i = 0; i < LED_GPIO_LEN; i++) {
        int8_t gpio = light_button_map[i];
        bool led_state = light_buffer[i];

        gpio_put(gpio, led_state);
    }

    last = now;
}

void light_set_button(uint8_t index, bool state, bool hid_override) {
    if (idle_timeout(hid_override)) {
        return;
    }

    if (index > LED_GPIO_LEN) {
        return;
    }

    light_buffer[index] = state;
}