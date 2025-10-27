#include "include/shell.h"
#include "include/string.h"
#include "include/terminal.h"
#include "include/keyboard.h"
#include "include/memory.h"
#include "include/io.h"
#include <stdbool.h>

// Оголошення strtok
extern char* strtok(char* str, const char* delim);

#define MAX_HISTORY 100
#define HISTORY_SIZE 100

// Константи для клавіш
#define KEY_LSHIFT 0x2A
#define KEY_RSHIFT 0x36
#define KEY_UP 0x48
#define KEY_DOWN 0x50

// Спеціальні коди для стрілок та скролу
#define KEY_UP_SCROLL    '\x1E'  // Shift + Up
#define KEY_DOWN_SCROLL  '\x1D'  // Shift + Down
#define KEY_UP_HISTORY   '\x1B'  // Up
#define KEY_DOWN_HISTORY '\x1F'  // Down

#define INPUT_BUFFER_SIZE 256
#define ACPI_PORT_PM1a_CNT 0x5004

// External terminal state from kernel.c
extern size_t terminal_row;
extern size_t terminal_column;
extern uint8_t terminal_color;

// Input buffer
static char input_buffer[INPUT_BUFFER_SIZE];
static size_t input_position = 0;

// Command history
static char command_history[MAX_HISTORY][256];
static int history_count = 0;
static int history_position = -1;
static int buffer_pos = 0;

char current_path[VFS_MAX_PATH] = "/";

// Структура для команд
struct command {
    const char* name;
    const char* description;
};

// Масив доступних команд
static const struct command commands[] = {
    {"help", "Display this help message"},
    {"clear", "Clear the terminal screen"},
    {"echo", "Display text or perform calculation"},
    {"sswtch", "Show or modify keyboard lock states"},
    {"meminfo", "Display memory usage statistics"},
    {"reboot", "Reboot the system"},
    {"shutdown", "Shutdown the system"},
    {"ls", "List directory contents"},
    {"cd", "Change current directory"},
    {"pwd", "Print working directory"},
    {"mkdir", "Create a new directory"},
    {"rmdir", "Remove an empty directory"},
    {"touch", "Create an empty file"},
    {"rm", "Remove a file"},
    {"cat", "Display file contents"},
    {"caps", "Toggle Caps Lock state"},
    {"num", "Toggle Num Lock state"}
};

void shell_initialize(void) {
    history_count = 0;
    history_position = -1;
    input_position = 0;
    input_buffer[0] = '\0';
    
    // Ініціалізація перших чотирьох введень
    const char* initial_commands[] = {
        "help",
        "clear",
        "echo Welcome to Axiom OS!",
        "meminfo"
    };
    
    for (int i = 0; i < 4; i++) {
        add_to_history(initial_commands[i]);
        handle_command(initial_commands[i]);
    }
}

void add_to_history(const char* cmd) {
    if (strlen(cmd) == 0) return;
    
    // Shift history up
    for (int i = HISTORY_SIZE - 1; i > 0; i--) {
        strcpy(command_history[i], command_history[i-1]);
    }
    
    strcpy(command_history[0], cmd);
    if (history_count < HISTORY_SIZE) history_count++;
    history_position = -1;
}

void navigate_history(int direction) {
    if (history_count == 0) return;
    
    clear_current_line();
    
    // Оновлюємо позицію в історії
    if (direction != 0) {
        history_position += direction;
        if (history_position < 0) history_position = 0;
        if (history_position >= history_count) history_position = history_count - 1;
    }
    
    // Копіюємо команду з історії
    if (history_position >= 0) {
        strcpy(input_buffer, command_history[history_position]);
        buffer_pos = strlen(input_buffer);
        terminal_write(input_buffer, buffer_pos);
    }
}

void print_memory_info(void) {
    size_t total = get_total_memory();
    size_t free = get_free_memory();
    size_t used = total - free;
    char num_str[32];
    
    terminal_writestring("\nMemory Information:\n");
    
    terminal_writestring("  Total: ");
    int_to_str(total / 1024, num_str);
    terminal_writestring(num_str);
    terminal_writestring(" KB\n");
    
    terminal_writestring("  Used:  ");
    int_to_str(used / 1024, num_str);
    terminal_writestring(num_str);
    terminal_writestring(" KB\n");
    
    terminal_writestring("  Free:  ");
    int_to_str(free / 1024, num_str);
    terminal_writestring(num_str);
    terminal_writestring(" KB\n");
}

void cmd_ls(const char* path) {
    struct vfs_dentry dentry;
    vfs_off_t offset = 0;
    vfs_ino_t dir_ino;
    
    if (!path || !*path) {
        path = current_path;
    }
    
    dir_ino = vfs_lookup(path);
    if (!dir_ino) {
        terminal_write_error("Directory not found\n");
        return;
    }
    
    while (vfs_readdir(dir_ino, &dentry, &offset) > 0) {
        if (dentry.file_type == VFS_TYPE_DIR) {
            terminal_write_system(dentry.name);
            terminal_writestring("/");
        } else {
            terminal_write_user(dentry.name);
        }
        terminal_writestring("  ");
    }
    terminal_writestring("\n");
}

void cmd_cd(const char* path) {
    if (!path || !*path) {
        strcpy(current_path, "/");
        return;
    }
    
    vfs_ino_t dir_ino = vfs_lookup(path);
    if (!dir_ino) {
        terminal_write_error("Directory not found\n");
        return;
    }
    
    struct vfs_inode inode;
    if (vfs_stat(dir_ino, &inode) < 0 || (inode.mode & VFS_TYPE_DIR) == 0) {
        terminal_write_error("Not a directory\n");
        return;
    }
    
    if (path[0] == '/') {
        strncpy(current_path, path, VFS_MAX_PATH-1);
    } else {
        if (strcmp(current_path, "/") == 0) {
            snprintf(current_path, VFS_MAX_PATH, "/%s", path);
        } else {
            snprintf(current_path, VFS_MAX_PATH, "%s/%s", current_path, path);
        }
    }
}

void cmd_pwd(void) {
    terminal_writestring(current_path);
    terminal_writestring("\n");
}

// Add implementation of other file operations...

void cmd_rm(const char* path) {
    if (!path || !*path) {
        terminal_write_error("Usage: rm <file>\n");
        return;
    }

    if (vfs_unlink(path) < 0) {
        terminal_write_error("Failed to remove file\n");
    }
}

void cmd_rmdir(const char* path) {
    if (!path || !*path) {
        terminal_write_error("Usage: rmdir <directory>\n");
        return;
    }

    if (vfs_rmdir(path) < 0) {
        terminal_write_error("Failed to remove directory\n");
        terminal_write_error("Make sure it's empty and is a directory\n");
    }
}

void cmd_cat(const char* filename) {
    if (!filename || !*filename) {
        terminal_write_error("Usage: cat <file>\n");
        return;
    }

    vfs_ino_t ino = vfs_lookup(filename);
    if (!ino) {
        terminal_write_error("File not found\n");
        return;
    }

    struct vfs_inode inode;
    if (vfs_stat(ino, &inode) < 0) {
        terminal_write_error("Failed to get file info\n");
        return;
    }

    // Check if it's a regular file
    if ((inode.mode & VFS_TYPE_FILE) == 0) {
        terminal_write_error("Not a regular file\n");
        return;
    }

    // Allocate buffer for reading
    char* buffer = malloc(VFS_BLOCK_SIZE);
    if (!buffer) {
        terminal_write_error("Failed to allocate read buffer\n");
        return;
    }

    // Read and display file contents
    vfs_off_t offset = 0;
    int bytes_read;
    while ((bytes_read = vfs_read(ino, buffer, VFS_BLOCK_SIZE, offset)) > 0) {
        for (int i = 0; i < bytes_read; i++) {
            terminal_putchar(buffer[i]);
        }
        offset += bytes_read;
    }

    if (bytes_read < 0) {
        terminal_write_error("\nError reading file\n");
    }

    free(buffer);
}

void handle_command(const char* cmd) {
    if (!cmd || !*cmd) return;
    
    char cmd_copy[256];
    strcpy(cmd_copy, cmd);
    
    // Розбиваємо команду на частини
    char* token = strtok(cmd_copy, " ");
    if (!token) return;
    
    // Обробляємо команди
    if (strcmp(token, "help") == 0) {
        // Викликаємо cmd_help без аргументів, щоб показати список всіх команд
        cmd_help(0, (char**)NULL);
    }
    else if (strcmp(token, "clear") == 0) {
        terminal_clear();
        show_prompt();
    }
    else if (strcmp(token, "echo") == 0) {
        const char* next_token = strtok(NULL, "");
        if (next_token) {
            terminal_writestring(next_token);
            terminal_writestring("\n");
        }
    }
    else if (strcmp(token, "sswtch") == 0) {
        if (strcmp(token, "sswtch") == 0) {
            terminal_write_system("\nKeyboard state:\n");
            terminal_write_system("  CAPS LOCK: ");
            terminal_write_user(is_caps_lock_on() ? "ON\n" : "OFF\n");
            terminal_write_system("  NUM LOCK:  ");
            terminal_write_user(is_num_lock_on() ? "ON\n" : "OFF\n");
        } else {
            char* args = token + 7;
            if (strncmp(args, "-cl ", 4) == 0) {
                char* value = args + 4;
                int new_state = (strcmp(value, "on") == 0 || strcmp(value, "true") == 0);
                // Set caps lock state
                if (is_caps_lock_on() != new_state) {
                    // Toggle caps lock
                    keyboard_toggle_caps_lock();
                }
                terminal_writestring("\nCAPS LOCK set to: ");
                terminal_writestring(new_state ? "ON" : "OFF");
            }
            else if (strncmp(args, "-nl ", 4) == 0) {
                char* value = args + 4;
                int new_state = (strcmp(value, "on") == 0 || strcmp(value, "true") == 0);
                // Set num lock state
                if (is_num_lock_on() != new_state) {
                    // Toggle num lock
                    keyboard_toggle_num_lock();
                }
                terminal_writestring("\nNUM LOCK set to: ");
                terminal_writestring(new_state ? "ON" : "OFF");
            }
            else {
                terminal_writestring("\nInvalid sswtch command. Usage:\n");
                terminal_writestring("  sswtch         - Show current state\n");
                terminal_writestring("  sswtch -cl on  - Turn caps lock on\n");
                terminal_writestring("  sswtch -cl off - Turn caps lock off\n");
                terminal_writestring("  sswtch -nl on  - Turn num lock on\n");
                terminal_writestring("  sswtch -nl off - Turn num lock off\n");
            }
        }
    }
    else if (strcmp(token, "meminfo") == 0) {
        terminal_write_system("\nMemory Information:\n");
        terminal_write_system("  Total: ");
        char num_str[32];
        int_to_str(get_total_memory() / 1024, num_str);
        terminal_write_user(num_str);
        terminal_write_system(" KB\n");
        
        terminal_write_system("  Used:  ");
        int_to_str((get_total_memory() - get_free_memory()) / 1024, num_str);
        terminal_write_user(num_str);
        terminal_write_system(" KB\n");
        
        terminal_write_system("  Free:  ");
        int_to_str(get_free_memory() / 1024, num_str);
        terminal_write_user(num_str);
        terminal_write_system(" KB\n");
    }
    else if (strcmp(token, "reboot") == 0) {
        terminal_write_system("\nRebooting...");
        outb(0x64, 0xFE);
    }
    else if (strcmp(token, "shutdown") == 0) {
        terminal_write_system("\nShutting down...");
        outw(ACPI_PORT_PM1a_CNT, 0x2000);
        outb(0x64, 0xFE);
        asm volatile("hlt");
    }
    else if (strcmp(token, "ls") == 0) {
        const char* path = strtok(NULL, " ");
        cmd_ls(path);
    }
    else if (strcmp(token, "cd") == 0) {
        const char* path = strtok(NULL, " ");
        cmd_cd(path);
    }
    else if (strcmp(token, "pwd") == 0) {
        cmd_pwd();
    }
    else if (strcmp(token, "mkdir") == 0) {
        const char* path = strtok(NULL, " ");
        if (path) {
            vfs_mkdir(path, VFS_TYPE_DIR | VFS_PERM_READ | VFS_PERM_WRITE | VFS_PERM_EXEC);
        } else {
            terminal_writestring("Usage: mkdir <path>\n");
        }
    }
    else if (strcmp(token, "touch") == 0) {
        const char* path = strtok(NULL, " ");
        if (path) {
            vfs_create(path, VFS_TYPE_FILE | VFS_PERM_READ | VFS_PERM_WRITE);
        } else {
            terminal_writestring("Usage: touch <path>\n");
        }
    }
    else if (strcmp(token, "rm") == 0) {
        const char* path = strtok(NULL, " ");
        cmd_rm(path);
    }
    else if (strcmp(token, "rmdir") == 0) {
        const char* path = strtok(NULL, " ");
        cmd_rmdir(path);
    }
    else if (strcmp(token, "cat") == 0) {
        const char* path = strtok(NULL, " ");
        cmd_cat(path);
    }
    else if (strcmp(token, "caps") == 0) {
        // Перемикаємо Caps Lock через функцію
        keyboard_toggle_caps_lock();
        terminal_writestring(is_caps_lock_on() ? "Caps Lock: ON\n" : "Caps Lock: OFF\n");
    }
    else if (strcmp(token, "num") == 0) {
        // Перемикаємо Num Lock через функцію
        keyboard_toggle_num_lock();
        terminal_writestring(is_num_lock_on() ? "Num Lock: ON\n" : "Num Lock: OFF\n");
    }
    else {
        terminal_write_error("\nUnknown command: ");
        terminal_write_error(token);
        terminal_writestring("\n");
    }
}

void shell_handle_input(char c) {
    // Обробка спеціальних клавіш для скролу та історії
    switch (c) {
        case KEY_UP_SCROLL:
            terminal_scroll(-1);  // Скрол вгору
            return;
        case KEY_DOWN_SCROLL:
            terminal_scroll(1);   // Скрол вниз
            return;
        case KEY_UP_HISTORY:
            if (history_position < history_count - 1) {
                history_position++;
                navigate_history(0);
            }
            return;
        case KEY_DOWN_HISTORY:
            if (history_position > 0) {
                history_position--;
                navigate_history(0);
            } else if (history_position == 0) {
                history_position = -1;
                clear_current_line();
            }
            return;
    }

    // Обробка Backspace
    if (c == '\b') {
        if (buffer_pos > 0) {
            buffer_pos--;
            terminal_putchar('\b');
            terminal_putchar(' ');
            terminal_putchar('\b');
            input_buffer[buffer_pos] = '\0';
        }
        return;
    }

    // Обробка Enter
    if (c == '\n') {
        terminal_putchar('\n');
        input_buffer[buffer_pos] = '\0';
        
        if (buffer_pos > 0) {
            // Додаємо команду в історію
            add_to_history(input_buffer);
            
            // Обробляємо команду
            handle_command(input_buffer);
        }
        
        // Очищаємо буфер і показуємо новий промпт
        buffer_pos = 0;
        history_position = -1;
        show_prompt();
        return;
    }

    // Обробка звичайних символів
    if (buffer_pos < 255 && c >= 32 && c <= 126) {
        input_buffer[buffer_pos++] = c;
        terminal_putchar(c);
    }
}

void clear_current_line(void) {
    while (buffer_pos > 0) {
        terminal_putchar('\b');
        terminal_putchar(' ');
        terminal_putchar('\b');
        buffer_pos--;
    }
    input_buffer[0] = '\0';
}

void show_prompt(void) {
    terminal_write("axiom> ", 7);
}

void cmd_help(int argc, char** argv) {
    // Виведення списку всіх команд
    terminal_writestring("Available commands:\n");
    terminal_writestring("-----------------\n");
    for (int i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        terminal_writestring(commands[i].name);
        terminal_writestring(" - ");
        terminal_writestring(commands[i].description);
        terminal_writestring("\n");
    }
}