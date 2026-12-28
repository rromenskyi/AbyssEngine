#ifndef ABYSS_FIRST_START_H
#define ABYSS_FIRST_START_H

#include <stdbool.h>

// If there is no configuration file, asks where the game is and writes one. Nothing can be drawn without the files of
// the game, so this uses the windows of the system. Returns false if the user gives up.
bool FirstStart_Run(const char *config_path);

#endif // ABYSS_FIRST_START_H
