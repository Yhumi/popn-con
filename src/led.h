#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

void light_init();
void light_update();

bool* get_light_buffer();

void light_set_button(uint8_t index, bool state, bool hid);