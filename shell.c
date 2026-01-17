#include "include/shell.h"
#include "include/string.h"
#include "include/terminal.h"
#include "include/keyboard.h"
#include "include/memory.h"
#include "include/io.h"
#include "fs/simple_fs.h"
void cmd_help(void);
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
    {"random", "Generate random numbers"},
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
    {"num", "Toggle Num Lock state"},
    {"neofetch", "Display system information and logo"},
    {"resize", "Change terminal size (resize <width> <height>)"}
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
    if (!path || !*path) path = "/";
    
    terminal_write_system("\nDirectory listing of: ");
    terminal_writestring(path);
    terminal_writestring("\n");
    terminal_write_system("---------------------------------\n");
    
    // Use fs_list to obtain entries (keeps listing logic in one place)
    fs_node_t* entries[FS_MAX_FILES];
    int count = fs_list(path, entries);
    if (count <= 0) {
        terminal_write_system("(empty directory)\n");
    } else {
        for (int i = 0; i < count; i++) {
            fs_node_t* node = entries[i];
            terminal_write_system("[");
            if (node->type == FS_TYPE_DIR) {
                terminal_write_system("DIR ");
            } else {
                terminal_write_system("FILE");
            }
            terminal_write_system("] '");
            terminal_writestring(node->name);
            terminal_write_system("' (");
            char size_str[16];
            snprintf(size_str, 16, "%d", (int)node->size);
            terminal_writestring(size_str);
            terminal_write_system(" bytes)\n");
        }
    }
    terminal_write_system("---------------------------------\n");
}

void cmd_cd(const char* path) {
    if (!path || !*path) {
        strcpy(current_path, "/");
        return;
    }
    
    if (strcmp(path, "/") == 0) {
        strcpy(current_path, "/");
    } else if (strcmp(path, "..") == 0) {
        char* last = strrchr(current_path, '/');
        if (last && last != current_path) {
            *last = '\0';
        } else {
            strcpy(current_path, "/");
        }
    } else {
        if (strcmp(current_path, "/") == 0) {
            snprintf(current_path, VFS_MAX_PATH, "/%s", path);
        } else {
            snprintf(current_path, VFS_MAX_PATH, "%s/%s", current_path, path);
        }
    }
    
    terminal_write_system("Current: ");
    terminal_writestring(current_path);
    terminal_writestring("\n");
}

void cmd_pwd(void) {
    terminal_writestring(current_path);
    terminal_writestring("\n");
}

void cmd_mkdir(const char* path) {
    if (!path || !*path) {
        terminal_write_error("Usage: mkdir <path>\n");
        return;
    }
    
    int rc = fs_create(path, FS_TYPE_DIR);
    if (rc >= 0) {
        terminal_write_system("mkdir: Created directory '");
        terminal_writestring(path);
        terminal_write_system("'\n");
    } else {
        terminal_write_error("mkdir: Failed to create directory\n");
    }
}

void cmd_rmdir(const char* path) {
    if (!path || !*path) {
        terminal_write_error("Usage: rmdir <directory>\n");
        return;
    }
    
    int rc = fs_delete(path);
    if (rc == 0) {
        terminal_write_system("rmdir: Removed directory '");
        terminal_writestring(path);
        terminal_write_system("'\n");
    } else {
        terminal_write_error("rmdir: Failed to remove directory\n");
    }
}

void cmd_touch(const char* path) {
    if (!path || !*path) {
        terminal_write_error("Usage: touch <path>\n");
        return;
    }
    
    int rc = fs_create(path, FS_TYPE_FILE);
    if (rc >= 0) {
        terminal_write_system("touch: Created file '");
        terminal_writestring(path);
        terminal_write_system("'\n");
    } else {
        terminal_write_error("touch: Failed to create file\n");
    }
}

void cmd_rm(const char* path) {
    if (!path || !*path) {
        terminal_write_error("Usage: rm <file>\n");
        return;
    }
    
    int rc = fs_delete(path);
    if (rc == 0) {
        terminal_write_system("rm: Removed file '");
        terminal_writestring(path);
        terminal_write_system("'\n");
    } else {
        terminal_write_error("rm: Failed to remove file\n");
    }
}

void cmd_cat(const char* filename) {
    if (!filename || !*filename) {
        terminal_write_error("Usage: cat <file>\n");
        return;
    }
    
    if (!fs_exists(filename)) {
        terminal_write_error("cat: File not found: ");
        terminal_writestring(filename);
        terminal_writestring("\n");
        return;
    }
    
    int fd = fs_open(filename);
    if (fd < 0) {
        terminal_write_error("cat: Cannot open file\n");
        return;
    }
    
    // Read and display file content
    char buffer[256];
    int bytes_read;
    while ((bytes_read = fs_read(fd, buffer, 256)) > 0) {
        terminal_write(buffer, bytes_read);
    }
    
    fs_close(fd);
    terminal_writestring("\n");
}

// write <file> <text...> - create/overwrite file with text
void cmd_write(const char* args) {
    if (!args || !*args) {
        terminal_write_error("Usage: write <file> <text>\n");
        return;
    }

    // Копіюємо аргументи для парсингу
    char tmp[256];
    strncpy(tmp, args, sizeof(tmp));
    tmp[sizeof(tmp)-1] = '\0';
    
    // Знаходимо перший пробіл (розділювач між ім'ям файлу та текстом)
    char* first_space = strchr(tmp, ' ');
    if (!first_space) {
        terminal_write_error("Usage: write <file> <text>\n");
        return;
    }
    
    // Розділяємо на filename та text
    *first_space = '\0';
    char* filename = tmp;
    char* text = first_space + 1;
    
    // Trim обох частин
    filename = trim(filename);
    if (!filename || !*filename) {
        terminal_write_error("Usage: write <file> <text>\n");
        return;
    }
    
    text = trim(text);
    if (!text) text = "";

    // Create file if it doesn't exist
    if (!fs_exists(filename)) {
        if (fs_create(filename, FS_TYPE_FILE) < 0) {
            terminal_write_error("write: Failed to create file\n");
            return;
        }
    }

    int fd = fs_open(filename);
    if (fd < 0) {
        terminal_write_error("write: Cannot open file\n");
        return;
    }

    // Write text to file (fs_write will overwrite existing content)
    size_t text_len = strlen(text);
    
    // fs_write повертає -1 при помилці, але 0 байтів - це валідний запис
    // Якщо текст порожній, все одно записуємо (очищаємо файл)
    int wrote = fs_write(fd, text, text_len);
    fs_close(fd);

    if (wrote < 0) {
        // Детальніша діагностика помилки
        if (text_len == 0) {
            // Спроба записати 0 байтів - це має працювати
            terminal_write_error("write: Failed to write (possible memory issue)\n");
        } else {
            terminal_write_error("write: Failed to write (possible memory issue)\n");
        }
    } else {
        terminal_write_system("write: Wrote ");
        char num[16];
        snprintf(num, sizeof(num), "%d", wrote);
        terminal_writestring(num);
        terminal_write_system(" bytes to '");
        terminal_writestring(filename);
        terminal_write_system("'\n");
    }
}

void cmd_neofetch(void) {
    const char* neofetch_logo[] = {
        "            __   __  _____    ____    __  __ ",
        "     /\\     \\ \\ / / |_   _|  / __ \\  |  \\/  |",
        "    /  \\     \\ V /    | |   | |  | | | \\  / |",
        "   / /\\ \\     > <     | |   | |  | | | |\\/| |",
        "  / ____ \\   / . \\   _| |_  | |__| | | |  | |",
        " /_/    \\_\\ /_/ \\_\\ |_____|  \\____/  |_|  |_|",
        "                                             "
    };

    // Save current color and set to cyan
    uint8_t old_color = terminal_color;
    terminal_color = VGA_COLOR_LIGHT_CYAN | (VGA_COLOR_BLACK << 4);

    // Print logo
    for (int i = 0; i < 7; i++) {
        terminal_writestring(neofetch_logo[i]);
        terminal_writestring("\n");
    }

    // Reset color
    terminal_color = old_color;

    // Print system information with different colors
    terminal_color = VGA_COLOR_WHITE | (VGA_COLOR_BLACK << 4);
    terminal_writestring("\nOS: Axiom OS 0.2 (beta)\n");
    
    terminal_color = VGA_COLOR_LIGHT_GREEN | (VGA_COLOR_BLACK << 4);
    terminal_writestring("Kernel: v0.2-beta\n");
    
    terminal_color = VGA_COLOR_LIGHT_MAGENTA | (VGA_COLOR_BLACK << 4);
    terminal_writestring("Memory: ");
    char mem_str[32];
    int_to_str(get_total_memory() / 1024, mem_str);
    terminal_writestring(mem_str);
    terminal_writestring(" KB total\n");
    
    terminal_color = VGA_COLOR_LIGHT_BLUE | (VGA_COLOR_BLACK << 4);
    terminal_writestring("Shell: Axiom Shell\n");
    
    // Reset to default color
    terminal_color = old_color;
}

// Функція для case-insensitive порівняння рядків
static int strcasecmp(const char* s1, const char* s2) {
    while (*s1 && *s2) {
        char c1 = *s1;
        char c2 = *s2;
        
        // Конвертуємо в нижній регістр
        if (c1 >= 'A' && c1 <= 'Z') c1 = c1 - 'A' + 'a';
        if (c2 >= 'A' && c2 <= 'Z') c2 = c2 - 'A' + 'a';
        
        if (c1 != c2) return c1 - c2;
        s1++;
        s2++;
    }
    
    // Перевіряємо, чи обидва рядки закінчилися
    char c1 = *s1;
    char c2 = *s2;
    if (c1 >= 'A' && c1 <= 'Z') c1 = c1 - 'A' + 'a';
    if (c2 >= 'A' && c2 <= 'Z') c2 = c2 - 'A' + 'a';
    
    return c1 - c2;
}

// Функція для визначення, чи є рядок математичним виразом
static int is_math_expression(const char* str) {
    if (!str || !*str) return 0;
    
    // Перевіряємо, чи рядок містить тільки числа, оператори та пробіли
    int has_digit = 0;
    int has_operator = 0;
    int prev_was_operator = 0;
    
    // Пропускаємо початкові пробіли
    while (*str == ' ' || *str == '\t') str++;
    
    // Перевіряємо, чи починається з мінуса (від'ємне число)
    if (*str == '-') {
        str++;
        // Після мінуса має бути цифра
        if (*str >= '0' && *str <= '9') {
            has_digit = 1;
        } else {
            return 0; // Мінус не перед числом - не вираз
        }
    }
    
    while (*str) {
        if (*str >= '0' && *str <= '9') {
            has_digit = 1;
            prev_was_operator = 0;
        } else if (*str == '+' || *str == '-' || *str == '*' || *str == '/' || *str == '^') {
            has_operator = 1;
            prev_was_operator = 1;
        } else if (*str == ' ' || *str == '\t') {
            // Пробіли дозволені
        } else {
            // Якщо є інший символ - це не вираз
            return 0;
        }
        str++;
    }
    
    // Вираз повинен містити хоча б одну цифру та один оператор
    // І не повинен закінчуватися оператором
    return (has_digit && has_operator && !prev_was_operator);
}

// Функція для парсингу числа (з підтримкою від'ємних)
static int parse_number(const char** str) {
    int sign = 1;
    int num = 0;
    
    // Пропускаємо пробіли
    while (**str == ' ' || **str == '\t') (*str)++;
    
    // Перевіряємо знак
    if (**str == '-') {
        sign = -1;
        (*str)++;
    } else if (**str == '+') {
        (*str)++;
    }
    
    // Парсимо цифри
    if (**str < '0' || **str > '9') {
        return 0; // Помилка
    }
    
    while (**str >= '0' && **str <= '9') {
        num = num * 10 + (**str - '0');
        (*str)++;
    }
    
    return sign * num;
}

// Функція для обчислення математичного виразу
static int calculate_expression(const char* expr) {
    int num1, num2;
    char op = 0;
    const char* p = expr;
    
    // Парсимо перше число
    num1 = parse_number(&p);
    
    // Пропускаємо пробіли
    while (*p == ' ' || *p == '\t') p++;
    
    // Парсимо оператор
    if (*p == '+' || *p == '-' || *p == '*' || *p == '/' || *p == '^') {
        op = *p;
        p++;
    } else {
        return 0; // Помилка - немає оператора
    }
    
    // Парсимо друге число
    num2 = parse_number(&p);
    
    // Обчислюємо результат
    switch (op) {
        case '+':
            return num1 + num2;
        case '-':
            return num1 - num2;
        case '*':
            return num1 * num2;
        case '/':
            if (num2 == 0) return 0; // Ділення на нуль
            return num1 / num2;
        case '^':
            {
                // Піднесення до степеня
                if (num2 < 0) return 0; // Від'ємний степінь не підтримується
                int result = 1;
                for (int i = 0; i < num2; i++) {
                    result *= num1;
                }
                return result;
            }
        default:
            return 0;
    }
}

// Simple random number generator
static uint32_t rng_state = 123456789;

uint32_t cmd_random_gen(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

void cmd_random(const char* args) {
    int count = 10;
    int min_val = 0;
    int max_val = 0;
    int has_range = 0;
    
    if (args && *args) {
        // Максимально спрощена логіка: парсимо все окремо
        char args_copy[256];
        strncpy(args_copy, args, sizeof(args_copy) - 1);
        args_copy[sizeof(args_copy) - 1] = '\0';
        trim(args_copy);
        
        // Шукаємо діапазон у форматі (min;max) або (min:max)
        const char* range_start = strchr(args_copy, '(');
        
        if (range_start) {
            // Є діапазон - парсимо його
            const char* semicolon = strchr(range_start, ';');
            const char* colon = strchr(range_start, ':');
            const char* range_end = strchr(range_start, ')');
            const char* separator = NULL;
            
            // Використовуємо перший знайдений роздільник
            if (semicolon && colon) {
                separator = (semicolon < colon) ? semicolon : colon;
            } else if (semicolon) {
                separator = semicolon;
            } else if (colon) {
                separator = colon;
            }
            
            // Парсимо діапазон (без зміни оригінального рядка)
            if (separator && range_end && separator < range_end) {
                // Парсимо min
                const char* min_str = range_start + 1;  // Пропускаємо '('
                while (*min_str == ' ' || *min_str == '\t') min_str++;
                min_val = 0;
                int min_parsed = 0;
                while (min_str < separator && *min_str >= '0' && *min_str <= '9') {
                    min_val = min_val * 10 + (*min_str - '0');
                    min_str++;
                    min_parsed = 1;
                }
                
                // Парсимо max
                const char* max_str = separator + 1;
                while (*max_str == ' ' || *max_str == '\t') max_str++;
                max_val = 0;
                int max_parsed = 0;
                while (max_str < range_end && *max_str >= '0' && *max_str <= '9') {
                    max_val = max_val * 10 + (*max_str - '0');
                    max_str++;
                    max_parsed = 1;
                }
                
                if (min_parsed && max_parsed && min_val <= max_val) {
                    has_range = 1;
                }
            }
            
            // Парсимо count з частини перед діапазоном (без зміни оригіналу)
            if (range_start > args_copy) {
                size_t count_len = range_start - args_copy;
                char count_part[256];
                if (count_len < sizeof(count_part)) {
                    strncpy(count_part, args_copy, count_len);
                    count_part[count_len] = '\0';
                    char* count_str = trim(count_part);
                    if (count_str && *count_str) {
                        count = 0;
                        while (*count_str >= '0' && *count_str <= '9') {
                            count = count * 10 + (*count_str - '0');
                            count_str++;
                        }
                    }
                }
            }
        } else {
            // Немає діапазону - парсимо тільки count
            char* count_str = trim(args_copy);
            if (count_str && *count_str) {
                count = 0;
                while (*count_str >= '0' && *count_str <= '9') {
                    count = count * 10 + (*count_str - '0');
                    count_str++;
                }
            }
        }
        
        if (count <= 0) count = 10;
    }
    
    terminal_writestring("Random numbers:\n");
    char num_str[32];
    
    // Перевіряємо, чи правильно встановлено діапазон
    if (has_range && min_val <= max_val && min_val >= 0 && max_val > min_val) {
        // Генеруємо числа в діапазоні [min_val, max_val]
        int range = max_val - min_val + 1;
        for (int i = 0; i < count; i++) {
            uint32_t raw = cmd_random_gen();
            int num = min_val + (int)(raw % range);
            int_to_str(num, num_str);
            terminal_writestring(num_str);
            terminal_writestring(" ");
            if ((i + 1) % 10 == 0) terminal_writestring("\n");
        }
    } else {
        // Генеруємо числа від -2^31 до 2^31-1 (повний діапазон int)
        for (int i = 0; i < count; i++) {
            uint32_t raw = cmd_random_gen();
            // Конвертуємо uint32_t в int (від -2^31 до 2^31-1)
            int num = (int)raw;
            int_to_str(num, num_str);
            terminal_writestring(num_str);
            terminal_writestring(" ");
            if ((i + 1) % 10 == 0) terminal_writestring("\n");
        }
    }
    terminal_writestring("\n");
}

void handle_command(const char* cmd) {
    if (!cmd || !*cmd) return;
    
    char cmd_copy[256];
    strcpy(cmd_copy, cmd);
    
    // Розбиваємо команду на частини
    char* token = strtok(cmd_copy, " ");
    if (!token) return;
    
    // Обробляємо команди (case-insensitive)
    if (strcasecmp(token, "help") == 0) {
        // Викликаємо cmd_help без аргументів, щоб показати список всіх команд
        cmd_help();
    }
    else if (strcasecmp(token, "clear") == 0) {
        terminal_clear();
        show_prompt();
    }
    else if (strcasecmp(token, "echo") == 0) {
        const char* next_token = strtok(NULL, "");
        if (next_token && *next_token) {
            // Перевіряємо, чи це математичний вираз
            char expr_copy[256];
            strncpy(expr_copy, next_token, sizeof(expr_copy) - 1);
            expr_copy[sizeof(expr_copy) - 1] = '\0';
            trim(expr_copy);
            
            if (is_math_expression(expr_copy)) {
                // Обчислюємо вираз
                int result = calculate_expression(expr_copy);
                char result_str[32];
                int_to_str(result, result_str);
                terminal_writestring(result_str);
                terminal_writestring("\n");
            } else {
                // Виводимо як текст
                terminal_writestring(next_token);
                terminal_writestring("\n");
            }
        } else {
            // Порожній echo - виводимо порожній рядок
            terminal_writestring("\n");
        }
    }
    else if (strcasecmp(token, "sswtch") == 0) {
        if (strcasecmp(token, "sswtch") == 0) {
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
    else if (strcasecmp(token, "meminfo") == 0) {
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
    else if (strcasecmp(token, "random") == 0) {
        const char* count = strtok(NULL, " ");
        cmd_random(count);
    }
    else if (strcasecmp(token, "reboot") == 0) {
        terminal_write_system("\nRebooting...");
        outb(0x64, 0xFE);
    }
    else if (strcasecmp(token, "shutdown") == 0) {
        terminal_write_system("\nShutting down...");
        outw(ACPI_PORT_PM1a_CNT, 0x2000);
        outb(0x64, 0xFE);
        asm volatile("hlt");
    }
    else if (strcasecmp(token, "ls") == 0) {
        char* path = strtok(NULL, " ");
        if (path) path = trim(path);
        cmd_ls(path);
    }
    else if (strcasecmp(token, "cd") == 0) {
        char* path = strtok(NULL, " ");
        if (path) path = trim(path);
        cmd_cd(path);
    }
    else if (strcasecmp(token, "pwd") == 0) {
        cmd_pwd();
    }
    else if (strcasecmp(token, "mkdir") == 0) {
        char* path = strtok(NULL, " ");
        if (path) {
            path = trim(path);
            cmd_mkdir(path);
        } else {
            terminal_writestring("Usage: mkdir <path>\n");
        }
    }
    else if (strcasecmp(token, "touch") == 0) {
        char* path = strtok(NULL, " ");
        if (path) {
            path = trim(path);
            cmd_touch(path);
        } else {
            terminal_writestring("Usage: touch <path>\n");
        }
    }
    else if (strcasecmp(token, "rm") == 0) {
        char* path = strtok(NULL, " ");
        if (path) path = trim(path);
        cmd_rm(path);
    }
    else if (strcasecmp(token, "rmdir") == 0) {
        char* path = strtok(NULL, " ");
        if (path) path = trim(path);
        cmd_rmdir(path);
    }
    else if (strcasecmp(token, "cat") == 0) {
        char* path = strtok(NULL, " ");
        if (path) path = trim(path);
        cmd_cat(path);
    }
    else if (strcasecmp(token, "write") == 0) {
        // write <file> <text...>
        char* args = strtok(NULL, "");
        if (args) args = trim(args);
        cmd_write(args);
    }
    else if (strcasecmp(token, "caps") == 0) {
        // Перемикаємо Caps Lock через функцію
        keyboard_toggle_caps_lock();
        terminal_writestring(is_caps_lock_on() ? "Caps Lock: ON\n" : "Caps Lock: OFF\n");
    }
    else if (strcasecmp(token, "num") == 0) {
        // Перемикаємо Num Lock через функцію
        keyboard_toggle_num_lock();
        terminal_writestring(is_num_lock_on() ? "Num Lock: ON\n" : "Num Lock: OFF\n");
    }
    else if (strcasecmp(token, "neofetch") == 0) {
        cmd_neofetch();
    }
    else {
        terminal_write_error("\nUnknown command: ");
        terminal_write_error(token);
        terminal_writestring("\n");
    }
}

void shell_handle_input(char c) {
    // Обробка Ctrl+C (переривання)
    if (c == '\x03') {  // ETX - End of Text (Ctrl+C)
        terminal_writestring("^C\n");
        clear_current_line();
        buffer_pos = 0;
        input_buffer[0] = '\0';
        history_position = -1;
        show_prompt();
        return;
    }
    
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

void cmd_help(void) {
    // Виведення списку всіх команд
    terminal_writestring("Available commands:\n");
    terminal_writestring("-----------------\n");
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        terminal_writestring(commands[i].name);
        terminal_writestring(" - ");
        terminal_writestring(commands[i].description);
        terminal_writestring("\n");
    }
    
    terminal_writestring("\nKeyboard shortcuts:\n");
    terminal_writestring("-----------------\n");
    terminal_writestring("Up/Down Arrow       - Navigate command history\n");
    terminal_writestring("Shift+Up Arrow      - Scroll terminal up\n");
    terminal_writestring("Shift+Down Arrow    - Scroll terminal down\n");
    terminal_writestring("Backspace           - Delete character\n");
    terminal_writestring("Enter               - Execute command\n");
}