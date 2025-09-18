#ifndef LOG_CAPTURE_H
#define LOG_CAPTURE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Platform detection
#ifdef _WIN32
    #include <windows.h>
    #include <tlhelp32.h>
    #include <psapi.h>
    #define PLATFORM_WINDOWS
#else
    #include <unistd.h>
    #include <sys/types.h>
    #include <dirent.h>
    #include <sys/stat.h>
    #include <pwd.h>
    #define PLATFORM_LINUX
#endif

// Process information structure
typedef struct ProcessInfo {
    int pid;
    char name[256];
    char user[256];
    time_t start_time;
    int memory_usage;
    char command_line[512];
} ProcessInfo;

// Function declarations
int capture_process_logs(char* log_buffer, size_t buffer_size);
int get_process_count();
ProcessInfo* get_process_list(int* count);
void free_process_list(ProcessInfo* processes, int count);
char* format_process_log(ProcessInfo* process);
int is_system_process(int pid);

// Platform-specific functions
#ifdef PLATFORM_WINDOWS
    int get_windows_processes(ProcessInfo* processes, int max_count);
    char* get_process_name_windows(DWORD pid);
    char* get_process_user_windows(DWORD pid);
    int get_process_memory_windows(DWORD pid);
#else
    int get_linux_processes(ProcessInfo* processes, int max_count);
    char* get_process_name_linux(pid_t pid);
    char* get_process_user_linux(pid_t pid);
    int get_process_memory_linux(pid_t pid);
#endif

#endif // LOG_CAPTURE_H
