#ifndef SOUND_H
#define SOUND_H

// Include types only if not already defined (for userspace tools)
#ifndef TOOLS_TYPES_H
#include <stdint.h>
#endif

// Initialize sound system
void sound_initialize(void);

// Play specific frequency
void sound_play_frequency(uint32_t frequency);

// Stop playing sound
void sound_stop(void);

// Play standard beep
void sound_beep(void);

// Play error beep
void sound_error_beep(void);

// Check if sound is currently playing
int sound_is_playing(void);

// Get current frequency
uint32_t sound_get_frequency(void);

// Play raw PCM samples (new function for wavplay)
void sound_play_samples(uint8_t* samples, uint32_t count, uint32_t sample_rate);

#endif
