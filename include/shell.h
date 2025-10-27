#ifndef SHELL_H
#define SHELL_H

#include "kernel.h"
#include <stddef.h>
#include <stdint.h>

#ifndef VFS_MAX_PATH
#define VFS_MAX_PATH 4096  // Тимчасове визначення, поки не підключимо vfs.h
#endif

#include "vfs.h" // Додаємо включення VFS заголовка

// Функції для роботи з терміналом
void clear_current_line(void);
void show_prompt(void);
void shell_initialize(void);
void shell_handle_input(char c);
void handle_command(const char* cmd);
void add_to_history(const char* cmd);
void navigate_history(int direction);

// File system commands
void cmd_ls(const char* path);
void cmd_cd(const char* path);
void cmd_pwd(void);
void cmd_mkdir(const char* path);
void cmd_rmdir(const char* path);
void cmd_touch(const char* path);
void cmd_rm(const char* path);
void cmd_mv(const char* src, const char* dst);
void cmd_cp(const char* src, const char* dst);
void cmd_cat(const char* path);
void cmd_rename(const char* old_path, const char* new_path);
void cmd_chmod(const char* path, const char* mode);

// Current working directory
extern char current_path[VFS_MAX_PATH];

#endif
