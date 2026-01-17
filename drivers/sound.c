#include "../include/sound.h"
#include "../include/io.h"
#include "../include/kernel.h"

#define PIT_FREQUENCY 1193180
#define TIMER2_PORT 0x42
#define TIMER2_MODE_PORT 0x43
#define PC_SPEAKER_PORT 0x61

// State tracking
static int speaker_enabled = 0;
static uint32_t current_frequency = 0;

void sound_initialize(void) {
    // Initially disable speaker
    outb(PC_SPEAKER_PORT, inb(PC_SPEAKER_PORT) & ~3);
    speaker_enabled = 0;
    current_frequency = 0;
}

void sound_play_frequency(uint32_t frequency) {
    if (frequency == 0) {
        sound_stop();
        return;
    }

    uint32_t divisor = PIT_FREQUENCY / frequency;
    
    // Configure PIT channel 2
    outb(TIMER2_MODE_PORT, 0xB6); // Channel 2, square wave mode
    
    // Set frequency divisor
    outb(TIMER2_PORT, divisor & 0xFF);
    outb(TIMER2_PORT, (divisor >> 8) & 0xFF);
    
    // Enable speaker if not already enabled
    if (!speaker_enabled) {
        outb(PC_SPEAKER_PORT, inb(PC_SPEAKER_PORT) | 3);
        speaker_enabled = 1;
    }
    
    current_frequency = frequency;
}

void sound_stop(void) {
    if (speaker_enabled) {
        outb(PC_SPEAKER_PORT, inb(PC_SPEAKER_PORT) & ~3);
        speaker_enabled = 0;
    }
    current_frequency = 0;
}

void sound_beep(void) {
    sound_play_frequency(1000);
    // Delay ~100ms
    for(volatile int i = 0; i < 100000; i++);
    sound_stop();
}

void sound_error_beep(void) {
    sound_play_frequency(200);
    // Delay ~200ms
    for(volatile int i = 0; i < 200000; i++);
    sound_stop();
}

int sound_is_playing(void) {
    return speaker_enabled;
}

uint32_t sound_get_frequency(void) {
    return current_frequency;
}

void sound_play_samples(uint8_t* samples, uint32_t count, uint32_t sample_rate) {
    if (!samples || count == 0) return;
    
    // Convert samples to frequencies and play
    // This is a simplified implementation
    for (uint32_t i = 0; i < count; i++) {
        uint32_t freq = 200 + (samples[i] * 1800 / 255);
        sound_play_frequency(freq);
        
        // Simple delay based on sample rate
        volatile int delay = 1193180 / (sample_rate * 100);
        for (volatile int j = 0; j < delay; j++);
    }
    
    sound_stop();
}