#include "../include/mouse.h"
#include "../include/io.h"
#include "../include/kernel.h"
#include "../include/terminal.h" 

// Mouse state
static uint8_t mouse_cycle = 0;
static int8_t mouse_byte[3];
static int32_t mouse_x = 0;
static int32_t mouse_y = 0;
static uint8_t mouse_buttons = 0;
static int scroll_offset = 0;
static int accumulated_scroll = 0;

// Mouse commands
#define MOUSE_WRITE 0xD4
#define MOUSE_ACK 0xFA
#define MOUSE_SET_DEFAULTS 0xF6
#define MOUSE_ENABLE_DATA_REPORTING 0xF4
#define MOUSE_ENABLE_SCROLL 0xF3

static void mouse_wait(uint8_t type) {
    uint32_t timeout = 100000;
    if (type == 0) {
        while (timeout--) {
            if ((inb(0x64) & 1) == 1) return;
        }
    } else {
        while (timeout--) {
            if ((inb(0x64) & 2) == 0) return;
        }
    }
}

static void mouse_write(uint8_t write) {
    mouse_wait(1);
    outb(0x64, MOUSE_WRITE);
    mouse_wait(1);
    outb(0x60, write);
}

static uint8_t mouse_read() {
    mouse_wait(0);
    return inb(0x60);
}

int mouse_handler(void) {
    uint8_t status = inb(0x64);
    if (!(status & 0x20)) return 0; // Not mouse data

    switch(mouse_cycle) {
        case 0:
            mouse_byte[0] = mouse_read();
            if (mouse_byte[0] & 0x08) mouse_cycle++;
            break;
        case 1:
            mouse_byte[1] = mouse_read();
            mouse_cycle++;
            break;
        case 2:
            mouse_byte[2] = mouse_read();
            mouse_buttons = mouse_byte[0] & 0x07;
            
            // Update internal mouse position for cursor
            mouse_x = (mouse_x + mouse_byte[1] < 0) ? 0 : 
                     (mouse_x + mouse_byte[1] >= VGA_WIDTH) ? VGA_WIDTH - 1 : 
                     mouse_x + mouse_byte[1];
            mouse_y = (mouse_y - mouse_byte[2] < 0) ? 0 : 
                     (mouse_y - mouse_byte[2] >= VGA_HEIGHT) ? VGA_HEIGHT - 1 : 
                     mouse_y - mouse_byte[2];
            
            // Handle scrolling (Y wheel movement is in the 4th bit)
            if (mouse_byte[0] & 0x08) {
                accumulated_scroll += mouse_byte[2];
                // Only scroll when we accumulate enough movement
                if (accumulated_scroll >= 4 || accumulated_scroll <= -4) {
                    scroll_offset += (accumulated_scroll > 0) ? -1 : 1;
                    accumulated_scroll = 0;
                    return 1;
                }
            }
            
            mouse_cycle = 0;
            break;
    }
    return 0;
}

void mouse_initialize(void) {
    uint8_t status;

    // Enable mouse device
    mouse_wait(1);
    outb(0x64, 0xA8);
    
    // Enable interrupts
    mouse_wait(1);
    outb(0x64, 0x20);
    mouse_wait(0);
    status = (inb(0x60) | 2);
    mouse_wait(1);
    outb(0x64, 0x60);
    mouse_wait(1);
    outb(0x60, status);
    
    // Use default settings
    mouse_write(MOUSE_SET_DEFAULTS);
    mouse_read();  // ACK
    
    // Enable mouse scroll wheel
    mouse_write(MOUSE_ENABLE_SCROLL);
    mouse_read();  // ACK
    mouse_write(0x00);  // Rate
    mouse_read();  // ACK
    
    // Enable data reporting
    mouse_write(MOUSE_ENABLE_DATA_REPORTING);
    mouse_read();  // ACK

    // Initialize mouse position and scroll state
    mouse_x = VGA_WIDTH / 2;
    mouse_y = VGA_HEIGHT / 2;
    scroll_offset = 0;
    accumulated_scroll = 0;
}

// Get current mouse state
void mouse_get_state(int32_t* x, int32_t* y, uint8_t* buttons) {
    *x = mouse_x;
    *y = mouse_y;
    *buttons = mouse_buttons;
}

// Get current scroll offset
int mouse_get_scroll_offset(void) {
    return scroll_offset;
}

// Reset scroll offset
void mouse_reset_scroll(void) {
    scroll_offset = 0;
    accumulated_scroll = 0;
    terminal_scroll(scroll_offset);
}
