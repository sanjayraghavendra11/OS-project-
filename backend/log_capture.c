#include "log_capture.h"

// Capture current process logs and format them
int capture_process_logs(char* log_buffer, size_t buffer_size) {
    if (!log_buffer || buffer_size == 0) {
        return -1;
    }
    
    int process_count = 0;
    ProcessInfo* processes = get_process_list(&process_count);
    
    if (!processes) {
        snprintf(log_buffer, buffer_size, "Error: Failed to get process list");
        return -1;
    }
    
    // Initialize buffer
    strcpy(log_buffer, "");
    
    // Add header
    char header[256];
    snprintf(header, sizeof(header), "Process Audit Log - %s - Total Processes: %d\n", 
             ctime(&(time_t){time(NULL)}), process_count);
    strncat(log_buffer, header, buffer_size - strlen(log_buffer) - 1);
    
    // Add process information (limit to first 10 processes to avoid buffer overflow)
    int max_processes = (process_count > 10) ? 10 : process_count;
    for (int i = 0; i < max_processes; i++) {
        char* process_log = format_process_log(&processes[i]);
        if (process_log) {
            strncat(log_buffer, process_log, buffer_size - strlen(log_buffer) - 1);
            strncat(log_buffer, "\n", buffer_size - strlen(log_buffer) - 1);
            free(process_log);
        }
    }
    
    free_process_list(processes, process_count);
    return 0;
}

// Get the number of running processes
int get_process_count() {
    int count = 0;
    ProcessInfo* processes = get_process_list(&count);
    if (processes) {
        free_process_list(processes, count);
    }
    return count;
}

// Get list of running processes
ProcessInfo* get_process_list(int* count) {
    if (!count) return NULL;

    *count = 0;

#ifdef PLATFORM_WINDOWS
    // First pass: count processes
    int total = get_windows_processes(NULL, 0);
#else
    int total = get_linux_processes(NULL, 0);
#endif

    if (total <= 0) {
        return NULL;
    }

    ProcessInfo* processes = (ProcessInfo*)malloc(sizeof(ProcessInfo) * total);
    if (!processes) {
        return NULL;
    }

#ifdef PLATFORM_WINDOWS
    int filled = get_windows_processes(processes, total);
#else
    int filled = get_linux_processes(processes, total);
#endif

    if (filled <= 0) {
        free(processes);
        return NULL;
    }

    *count = filled;
    return processes;
}

// Free process list memory
void free_process_list(ProcessInfo* processes, int count) {
    if (processes) {
        free(processes);
    }
}

// Format process information into a log string
char* format_process_log(ProcessInfo* process) {
    if (!process) return NULL;
    
    char* log = (char*)malloc(1024);
    if (!log) return NULL;
    
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&process->start_time));
    
    snprintf(log, 1024,
             "PID: %d | Name: %s | User: %s | Started: %s | Memory: %d KB | CMD: %s",
             process->pid, process->name, process->user, time_str, 
             process->memory_usage, process->command_line);
    
    return log;
}

// Check if a process is a system process
int is_system_process(int pid) {
    // Simple heuristic: system processes typically have low PIDs
    return (pid < 100);
}

#ifdef PLATFORM_WINDOWS

// Get Windows processes
int get_windows_processes(ProcessInfo* processes, int max_count) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }
    
    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);
    
    int count = 0;
    if (Process32First(hSnapshot, &pe32)) {
        do {
            if (processes && count < max_count) {
                processes[count].pid = pe32.th32ProcessID;
                strncpy(processes[count].name, pe32.szExeFile, sizeof(processes[count].name) - 1);
                processes[count].name[sizeof(processes[count].name) - 1] = '\0';
                
                // Get additional process information
                char* user = get_process_user_windows(pe32.th32ProcessID);
                if (user) {
                    strncpy(processes[count].user, user, sizeof(processes[count].user) - 1);
                    processes[count].user[sizeof(processes[count].user) - 1] = '\0';
                    free(user);
                } else {
                    strcpy(processes[count].user, "Unknown");
                }
                
                processes[count].start_time = time(NULL); // Simplified
                processes[count].memory_usage = get_process_memory_windows(pe32.th32ProcessID);
                strcpy(processes[count].command_line, pe32.szExeFile);
            }
            count++;
        } while (Process32Next(hSnapshot, &pe32));
    }
    
    CloseHandle(hSnapshot);
    return count;
}

// Get process name on Windows
char* get_process_name_windows(DWORD pid) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!hProcess) return NULL;
    
    char* name = (char*)malloc(MAX_PATH);
    if (!name) {
        CloseHandle(hProcess);
        return NULL;
    }
    
    DWORD size = MAX_PATH;
    if (QueryFullProcessImageNameA(hProcess, 0, name, &size)) {
        CloseHandle(hProcess);
        return name;
    }
    
    free(name);
    CloseHandle(hProcess);
    return NULL;
}

// Get process user on Windows
char* get_process_user_windows(DWORD pid) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!hProcess) return NULL;
    
    HANDLE hToken;
    if (!OpenProcessToken(hProcess, TOKEN_QUERY, &hToken)) {
        CloseHandle(hProcess);
        return NULL;
    }
    
    char* user = (char*)malloc(256);
    if (!user) {
        CloseHandle(hToken);
        CloseHandle(hProcess);
        return NULL;
    }
    
    DWORD size = 256;
    if (GetTokenInformation(hToken, TokenUser, user, size, &size)) {
        CloseHandle(hToken);
        CloseHandle(hProcess);
        strcpy(user, "System"); // Simplified
        return user;
    }
    
    free(user);
    CloseHandle(hToken);
    CloseHandle(hProcess);
    return NULL;
}

// Get process memory usage on Windows
int get_process_memory_windows(DWORD pid) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!hProcess) return 0;
    
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc))) {
        CloseHandle(hProcess);
        return (int)(pmc.WorkingSetSize / 1024); // Convert to KB
    }
    
    CloseHandle(hProcess);
    return 0;
}

#else // PLATFORM_LINUX

// Get Linux processes
int get_linux_processes(ProcessInfo* processes, int max_count) {
    DIR* proc_dir = opendir("/proc");
    if (!proc_dir) return 0;
    
    struct dirent* entry;
    int count = 0;
    
    while ((entry = readdir(proc_dir)) != NULL && (!processes || count < max_count)) {
        // Check if directory name is a number (PID)
        if (entry->d_type == DT_DIR && atoi(entry->d_name) > 0) {
            pid_t pid = atoi(entry->d_name);
            
            if (processes) {
                processes[count].pid = pid;
                
                char* name = get_process_name_linux(pid);
                if (name) {
                    strncpy(processes[count].name, name, sizeof(processes[count].name) - 1);
                    processes[count].name[sizeof(processes[count].name) - 1] = '\0';
                    free(name);
                } else {
                    strcpy(processes[count].name, "Unknown");
                }
                
                char* user = get_process_user_linux(pid);
                if (user) {
                    strncpy(processes[count].user, user, sizeof(processes[count].user) - 1);
                    processes[count].user[sizeof(processes[count].user) - 1] = '\0';
                    free(user);
                } else {
                    strcpy(processes[count].user, "Unknown");
                }
                
                processes[count].start_time = time(NULL); // Simplified
                processes[count].memory_usage = get_process_memory_linux(pid);
                strcpy(processes[count].command_line, processes[count].name);
            }
            count++;
        }
    }
    
    closedir(proc_dir);
    return count;
}

// Get process name on Linux
char* get_process_name_linux(pid_t pid) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/comm", pid);
    
    FILE* file = fopen(path, "r");
    if (!file) return NULL;
    
    char* name = (char*)malloc(256);
    if (!name) {
        fclose(file);
        return NULL;
    }
    
    if (fgets(name, 256, file)) {
        // Remove newline
        name[strcspn(name, "\n")] = 0;
        fclose(file);
        return name;
    }
    
    free(name);
    fclose(file);
    return NULL;
}

// Get process user on Linux
char* get_process_user_linux(pid_t pid) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    
    FILE* file = fopen(path, "r");
    if (!file) return NULL;
    
    char* user = (char*)malloc(256);
    if (!user) {
        fclose(file);
        return NULL;
    }
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "Uid:", 4) == 0) {
            // Extract UID and convert to username (simplified)
            strcpy(user, "user");
            break;
        }
    }
    
    fclose(file);
    return user;
}

// Get process memory usage on Linux
int get_process_memory_linux(pid_t pid) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    
    FILE* file = fopen(path, "r");
    if (!file) return 0;
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {
            int memory;
            if (sscanf(line, "VmRSS: %d kB", &memory) == 1) {
                fclose(file);
                return memory;
            }
        }
    }
    
    fclose(file);
    return 0;
}

#endif // PLATFORM_LINUX
