#ifndef MOUSE_H
#define MOUSE_H

#include <stdint.h>

// Mouse initialization and core functions
void mouse_initialize(void);
int mouse_handler(void);

// Mouse state functions
void mouse_get_state(int32_t* x, int32_t* y, uint8_t* buttons);
int mouse_get_scroll_offset(void);
void mouse_reset_scroll(void);

#endif
