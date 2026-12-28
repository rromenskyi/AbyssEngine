#ifndef ABYSS_PROCESS_H
#define ABYSS_PROCESS_H

#include <stdbool.h>
#include <stddef.h>

// Runs a tool that comes with the system, like "curl", and waits for its end. The arguments start with its name and end
// with NULL. True if it reports success. No shell is involved.
bool Process_RunTool(const char *const *arguments);

// The same for tools that print a single line. It is stored without its end. Not for Windows.
bool Process_ReadTool(const char *const *arguments, char *output, size_t size);
bool Process_IsInstalled(const char *name);

bool Process_GetOwnPath(char *path, size_t size);         // Of the running program
bool Process_Replace(const char *path, char **arguments); // Starts another program instead of this one, false on errors

#endif // ABYSS_PROCESS_H
