#include "simple_fs.h"
#include "../include/memory.h"
#include "../include/string.h"

// Simple in-memory filesystem
static fs_node_t fs_nodes[FS_MAX_FILES];
static fs_node_t* current_dir = NULL;
static int open_files[16];  // File descriptors
static size_t file_positions[16];  // File read positions

void fs_init(void) {
    // Initialize filesystem
    for (int i = 0; i < FS_MAX_FILES; i++) {
        fs_nodes[i].in_use = 0;
        fs_nodes[i].data = NULL;
    }
    
    // Create root directory
    fs_nodes[0].in_use = 1;
    fs_nodes[0].type = FS_TYPE_DIR;
    strcpy(fs_nodes[0].name, "/");
    fs_nodes[0].size = 0;
    fs_nodes[0].data = NULL;
    
    current_dir = &fs_nodes[0];
    
    // Initialize open files table
    for (int i = 0; i < 16; i++) {
        open_files[i] = -1;
        file_positions[i] = 0;
    }
}

// Find node by name in current directory
static int fs_find_in_dir(const char* name) {
    if (!name) return -1;
    char tmp[FS_MAX_FILENAME];
    // Normalize name: strip leading '/', trim whitespace and remove CR/LF
    size_t j = 0;
    const char* p = name;
    if (*p == '/') p++;
    while (*p && j < FS_MAX_FILENAME - 1) {
        if (*p == '\r' || *p == '\n') break;
        tmp[j++] = *p++;
    }
    tmp[j] = '\0';
    char* n = trim(tmp);

    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (!fs_nodes[i].in_use) continue;
        if (strcmp(fs_nodes[i].name, n) == 0) {
            return i;
        }
    }
    return -1;
}

// Find free node
static int fs_find_free(void) {
    for (int i = 1; i < FS_MAX_FILES; i++) {  // Skip root (index 0)
        if (!fs_nodes[i].in_use) return i;
    }
    return -1;
}

int fs_create(const char* path, fs_type_t type) {
    if (!path || !*path) return -1;

    // Simple names only (no path traversal). Make a local copy and normalize.
    char name_buf[FS_MAX_FILENAME];
    size_t j = 0;
    const char* p = path;
    if (*p == '/') p++;
    while (*p && j < FS_MAX_FILENAME - 1) {
        if (*p == '\r' || *p == '\n') break;
        name_buf[j++] = *p++;
    }
    name_buf[j] = '\0';
    char* name = trim(name_buf);

    if (!name || !*name) return -1;

    // Check if already exists - if so, create duplicate
    char final_name[FS_MAX_FILENAME];
    strcpy(final_name, name);
    
    if (fs_find_in_dir(final_name) >= 0) {
        // File exists, create duplicate with "_1" before extension
        char* dot = strrchr(final_name, '.');
        char base_name[FS_MAX_FILENAME];
        char ext[FS_MAX_FILENAME];
        
        if (dot && dot != final_name) {
            // Has extension
            size_t base_len = dot - final_name;
            strncpy(base_name, final_name, base_len);
            base_name[base_len] = '\0';
            strcpy(ext, dot);
            
            // Try to create name with "_1" before extension
            snprintf(final_name, FS_MAX_FILENAME, "%s_1%s", base_name, ext);
            
            // If "_1" version also exists, try "_2", "_3", etc.
            int counter = 1;
            while (fs_find_in_dir(final_name) >= 0 && counter < 100) {
                counter++;
                snprintf(final_name, FS_MAX_FILENAME, "%s_%d%s", base_name, counter, ext);
            }
        } else {
            // No extension, just append "_1"
            snprintf(final_name, FS_MAX_FILENAME, "%s_1", name);
            
            // If "_1" version also exists, try "_2", "_3", etc.
            int counter = 1;
            while (fs_find_in_dir(final_name) >= 0 && counter < 100) {
                counter++;
                snprintf(final_name, FS_MAX_FILENAME, "%s_%d", name, counter);
            }
        }
    }

    // Find free slot
    int idx = fs_find_free();
    if (idx < 0) return -1;  // No space

    fs_nodes[idx].in_use = 1;
    fs_nodes[idx].type = type;
    strcpy(fs_nodes[idx].name, final_name);
    fs_nodes[idx].size = 0;

    /* Allocate file data lazily: avoid allocating large buffers on touch/create.
       This prevents failures when heap is small or not initialised for big allocations. */
    if (type == FS_TYPE_FILE) {
        fs_nodes[idx].data = NULL; /* allocate on first write */
    } else {
        fs_nodes[idx].data = NULL;
    }

    return idx;
}

int fs_delete(const char* path) {
    if (!path || !*path) return -1;
    
    const char* name = path;
    if (*name == '/') name++;
    
    int idx = fs_find_in_dir(name);
    if (idx < 0 || idx == 0) return -1;  // Not found or root
    
    // Free data if file
    if (fs_nodes[idx].type == FS_TYPE_FILE && fs_nodes[idx].data) {
        free(fs_nodes[idx].data);
    }
    
    fs_nodes[idx].in_use = 0;
    return 0;
}

int fs_list(const char* path, fs_node_t** entries) {
    if (!entries) return 0;
    
    int count = 0;
    for (int i = 0; i < FS_MAX_FILES && count < FS_MAX_FILES; i++) {
        if (fs_nodes[i].in_use && i != 0) {  // Skip root in listing
            entries[count++] = &fs_nodes[i];
        }
    }
    return count;
}

int fs_open(const char* path) {
    if (!path || !*path) return -1;
    
    const char* name = path;
    if (*name == '/') name++;
    
    int idx = fs_find_in_dir(name);
    if (idx < 0 || fs_nodes[idx].type != FS_TYPE_FILE) {
        return -1;
    }
    
    // Find free file descriptor
    for (int i = 0; i < 16; i++) {
        if (open_files[i] == -1) {
            open_files[i] = idx;
            file_positions[i] = 0;  // Reset read position
            return i;
        }
    }
    return -1;
}

int fs_close(int fd) {
    if (fd < 0 || fd >= 16) return -1;
    open_files[fd] = -1;
    file_positions[fd] = 0;  // Reset position
    return 0;
}

int fs_read(int fd, void* buf, size_t count) {
    if (fd < 0 || fd >= 16 || open_files[fd] < 0) return -1;
    
    int idx = open_files[fd];
    fs_node_t* node = &fs_nodes[idx];
    
    if (node->type != FS_TYPE_FILE) return -1;

    /* If file has no data buffer allocated yet, treat as empty file */
    if (!node->data || node->size == 0) return 0;

    // Check if we've read everything
    if (file_positions[fd] >= node->size) return 0;

    // Calculate how much we can read
    size_t remaining = node->size - file_positions[fd];
    size_t to_read = count;
    if (to_read > remaining) to_read = remaining;

    if (to_read > 0) {
        memcpy(buf, (char*)node->data + file_positions[fd], to_read);
        file_positions[fd] += to_read;
    }

    return (int)to_read;
}

int fs_write(int fd, const void* buf, size_t count) {
    if (fd < 0 || fd >= 16 || open_files[fd] < 0) return -1;
    
    int idx = open_files[fd];
    fs_node_t* node = &fs_nodes[idx];
    
    if (node->type != FS_TYPE_FILE) return -1;

    size_t old_size = node->size;
    size_t new_size = count;

    if (new_size > FS_MAX_FILESIZE) {
        new_size = FS_MAX_FILESIZE;
        // Optionally print an error or warning about truncation
    }

    // Обробка випадку, коли new_size == 0 (очищення файлу)
    if (new_size == 0) {
        // Якщо файл має дані, звільняємо їх
        if (node->data) {
            free(node->data);
            node->data = NULL;
        }
        node->size = 0;
        return 0;
    }

    // Виділяємо або перерозподіляємо пам'ять
    if (!node->data) {
        // Перший запис - виділяємо нову пам'ять
        node->data = malloc(new_size);
        if (!node->data) return -1;
    } else if (new_size != old_size) {
        // Змінюємо розмір - використовуємо realloc
        void* new_data = realloc(node->data, new_size);
        if (!new_data) {
            // Якщо realloc не вдався, спробуємо виділити новий блок
            void* temp = malloc(new_size);
            if (!temp) return -1;
            // Копіюємо старі дані (якщо новий розмір більший)
            if (old_size > 0 && old_size < new_size) {
                memcpy(temp, node->data, old_size);
            }
            free(node->data);
            node->data = temp;
        } else {
            node->data = new_data;
        }
    }

    // Копіюємо нові дані з buf
    if (new_size > 0 && buf) {
        memcpy(node->data, buf, new_size);
    }
    node->size = new_size;

    return (int)new_size;
}

int fs_stat(const char* path, fs_node_t* out) {
    if (!path || !*path || !out) return -1;
    
    const char* name = path;
    if (*name == '/') name++;
    
    int idx = fs_find_in_dir(name);
    if (idx < 0) return -1;
    
    memcpy(out, &fs_nodes[idx], sizeof(fs_node_t));
    return 0;
}

int fs_exists(const char* path) {
    if (!path || !*path) return 0;
    
    const char* name = path;
    if (*name == '/') name++;
    
    return fs_find_in_dir(name) >= 0 ? 1 : 0;
}

fs_node_t* fs_get_node(int index) {
    if (index < 0 || index >= FS_MAX_FILES) return NULL;
    return &fs_nodes[index];
}

