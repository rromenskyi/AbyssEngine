#include "Process.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else // _WIN32
#include <limits.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif // __APPLE__
extern char **environ;
#endif // _WIN32

#ifdef _WIN32

#define COMMAND_LENGTH 8192

// Paths and addresses contain no quotes, so putting all arguments between them is enough
static bool Process__Start(const char *program, const char *const *arguments, bool hidden,
                           PROCESS_INFORMATION *process) {
    char   command[COMMAND_LENGTH];
    size_t length = 0;
    for (int i = 0; arguments[i] != NULL; i++) {
        const int count =
            snprintf(&command[length], sizeof(command) - length, "%s\"%s\"", i == 0 ? "" : " ", arguments[i]);
        if (count < 0 || (size_t)count >= sizeof(command) - length || strchr(arguments[i], '"') != NULL) {
            return false;
        }
        length += (size_t)count;
    }
    STARTUPINFOA startup = {.cb = sizeof(startup)};
    return CreateProcessA(program, command, NULL, NULL, FALSE, hidden ? CREATE_NO_WINDOW : 0, NULL, NULL, &startup,
                          process) != 0;
}

bool Process_RunTool(const char *const *arguments) {
    // Never a program with the same name from another folder
    char                system[MAX_PATH];
    char                program[MAX_PATH * 2];
    PROCESS_INFORMATION process = {0};
    DWORD               code    = 1;
    const UINT          length  = GetSystemDirectoryA(system, sizeof(system));
    if (length == 0 || length >= sizeof(system)) {
        return false;
    }
    snprintf(program, sizeof(program), "%s\\%s.exe", system, arguments[0]);
    if (!Process__Start(program, arguments, true, &process)) {
        return false;
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return code == 0;
}

bool Process_GetOwnPath(char *path, size_t size) {
    const DWORD length = GetModuleFileNameA(NULL, path, (DWORD)size);
    return length > 0 && length < size;
}

bool Process_Replace(const char *path, char **arguments) {
    PROCESS_INFORMATION process = {0};
    if (!Process__Start(path, (const char *const *)arguments, false, &process)) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    exit(0);
}

#else // _WIN32

bool Process_RunTool(const char *const *arguments) {
    pid_t process;
    int   status = 0;
    // The function only reads the arguments, its type is older than const
    if (posix_spawnp(&process, arguments[0], NULL, NULL, (char *const *)arguments, environ) != 0) {
        return false;
    }
    return waitpid(process, &status, 0) == process && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

bool Process_GetOwnPath(char *path, size_t size) {
    char resolved[PATH_MAX];
#ifdef __APPLE__
    char     found[PATH_MAX];
    uint32_t length = sizeof(found);
    if (_NSGetExecutablePath(found, &length) != 0 || realpath(found, resolved) == NULL) {
        return false;
    }
#else  // __APPLE__
    if (realpath("/proc/self/exe", resolved) == NULL) {
        return false;
    }
#endif // __APPLE__
    return (size_t)snprintf(path, size, "%s", resolved) < size;
}

bool Process_Replace(const char *path, char **arguments) {
    execv(path, arguments);
    return false;
}

#endif // _WIN32
