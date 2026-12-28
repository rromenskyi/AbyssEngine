#ifndef ABYSS_UPDATE_MANIFEST_H
#define ABYSS_UPDATE_MANIFEST_H

#include "../util/Sha256.h"
#include <stdbool.h>

#define UPDATE_FILE_LENGTH 80

// The newest build as described by the text file that is published with it:
//   build 42
//   macos-arm64 <SHA-256> <file name>
typedef struct UpdateManifest {
    int  build;
    char hash[SHA256_TEXT_LENGTH + 1];
    char file[UPDATE_FILE_LENGTH];
} UpdateManifest;

// Returns false if the text is broken or there is nothing for the platform
bool UpdateManifest_Parse(UpdateManifest *result, const char *text, const char *platform);

#endif // ABYSS_UPDATE_MANIFEST_H
