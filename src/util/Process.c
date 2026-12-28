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

static bool Process__Run(const char *const *arguments, const posix_spawn_file_actions_t *actions, int write_end) {
    pid_t process;
    int   status = 0;
    // The function only reads the arguments, its type is older than const
    const bool started = posix_spawnp(&process, arguments[0], actions, NULL, (char *const *)arguments, environ) == 0;
    if (write_end >= 0) { // Otherwise the reader would wait for more forever
        close(write_end);
    }
    return started && waitpid(process, &status, 0) == process && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

bool Process_RunTool(const char *const *arguments) { return Process__Run(arguments, NULL, -1); }

bool Process_ReadTool(const char *const *arguments, char *output, size_t size) {
    int                        pipes[2];
    posix_spawn_file_actions_t actions;
    if (size == 0 || pipe(pipes) != 0) {
        return false;
    }
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, pipes[1], STDOUT_FILENO);
    posix_spawn_file_actions_addclose(&actions, pipes[0]);
    posix_spawn_file_actions_addclose(&actions, pipes[1]);
    // A line is much shorter than what a pipe holds, so it can be read after the end
    const bool result = Process__Run(arguments, &actions, pipes[1]);
    posix_spawn_file_actions_destroy(&actions);
    const ssize_t length = read(pipes[0], output, size - 1);
    close(pipes[0]);
    output[length > 0 ? length : 0] = '\0';
    output[strcspn(output, "\r\n")] = '\0';
    return result && output[0] != '\0';
}

bool Process_IsInstalled(const char *name) {
    const char *paths = getenv("PATH");
    char        full[PATH_MAX];
    while (paths != NULL && *paths != '\0') {
        const size_t length = strcspn(paths, ":");
        if ((size_t)snprintf(full, sizeof(full), "%.*s/%s", (int)length, paths, name) < sizeof(full) &&
            access(full, X_OK) == 0) {
            return true;
        }
        paths += length + (paths[length] == ':');
    }
    return false;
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
