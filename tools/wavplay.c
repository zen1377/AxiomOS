#include "types.h"
#include "syscalls.h"
#include "stdio_custom.h"
#include "../include/sound.h"
#include "../include/string.h"

// RIFF/WAV structures
#define RIFF_MAGIC 0x46464952  // "RIFF"
#define WAVE_MAGIC 0x45564157  // "WAVE"
#define FMT_MAGIC  0x20746D66  // "fmt "

struct riff_header {
    uint32_t magic;      // "RIFF"
    uint32_t size;
    uint32_t format;     // "WAVE"
};

struct fmt_chunk {
    uint32_t magic;      // "fmt "
    uint32_t size;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
};

struct data_chunk {
    uint32_t magic;      // "data"
    uint32_t size;
};

void usage(const char* progname) {
    my_printf("Usage: %s <wav_file>\n", progname);
    my_printf("  Play a WAV file through PC Speaker\n");
}

// Convert 8-bit sample to frequency (simple mapping)
uint32_t sample_to_frequency(uint8_t sample) {
    // Map 0-255 to 200-2000 Hz
    return 200 + (sample * 1800 / 255);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        usage(argc > 0 ? argv[0] : "wavplay");
        exit(1);
    }
    
    const char* filename = argv[1];
    
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        my_printf("Error: Cannot open file %s\n", filename);
        exit(1);
    }
    
    // Read RIFF header
    struct riff_header riff;
    if (read(fd, &riff, sizeof(riff)) != sizeof(riff)) {
        my_printf("Error: Cannot read RIFF header\n");
        close(fd);
        exit(1);
    }
    
    if (riff.magic != RIFF_MAGIC) {
        my_printf("Error: Invalid RIFF magic\n");
        close(fd);
        exit(1);
    }
    
    if (riff.format != WAVE_MAGIC) {
        my_printf("Error: Not a WAVE file\n");
        close(fd);
        exit(1);
    }
    
    my_printf("Found WAV file\n");
    
    // Read chunks until we find "fmt " and "data"
    struct fmt_chunk fmt = {0};
    struct data_chunk data = {0};
    int found_fmt = 0, found_data = 0;
    
    while (!found_data) {
        char chunk_id[4];
        uint32_t chunk_size;
        
        if (read(fd, chunk_id, 4) != 4) break;
        if (read(fd, &chunk_size, sizeof(chunk_size)) != sizeof(chunk_size)) break;
        
        if (memcmp(chunk_id, "fmt ", 4) == 0) {
            found_fmt = 1;
            read(fd, &fmt, sizeof(fmt));
            my_printf("Audio format: %u\n", fmt.audio_format);
            my_printf("Channels: %u\n", fmt.num_channels);
            my_printf("Sample rate: %u\n", fmt.sample_rate);
            my_printf("Bits per sample: %u\n", fmt.bits_per_sample);
        } else if (memcmp(chunk_id, "data", 4) == 0) {
            found_data = 1;
            data.size = chunk_size;
        } else {
            // Skip unknown chunk
            lseek(fd, chunk_size, SEEK_CUR);
        }
    }
    
    if (!found_fmt || !found_data) {
        my_printf("Error: Missing fmt or data chunk\n");
        close(fd);
        exit(1);
    }
    
    my_printf("WAV details: %u Hz, %u bits, %u channels, %u bytes\n",
             fmt.sample_rate, fmt.bits_per_sample, fmt.num_channels, data.size);
    
    // For now, just show file info without playing
    // (actual playback would require kernel sound interface)
    my_printf("[Info] File parsed successfully. Playing is not implemented in host tools.\n");
    
    close(fd);
    return 0;
}

