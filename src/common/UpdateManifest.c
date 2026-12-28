#include "UpdateManifest.h"
#include <stdio.h>
#include <string.h>

// The name becomes a part of paths and addresses
static bool UpdateManifest__IsSafeName(const char *name) {
    static const char allowed[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.";
    return name[0] != '.' && name[0] != '-' && name[0] != '\0' && strspn(name, allowed) == strlen(name);
}

static bool UpdateManifest__IsHash(const char *text) {
    return strlen(text) == SHA256_TEXT_LENGTH && strspn(text, "0123456789abcdef") == SHA256_TEXT_LENGTH;
}

bool UpdateManifest_Parse(UpdateManifest *result, const char *text, const char *platform) {
    memset(result, 0, sizeof(*result));
    bool found = false;
    while (*text != '\0') {
        const size_t length = strcspn(text, "\r\n");
        char         line[256];
        char         key[32];
        char         hash[SHA256_TEXT_LENGTH + 2];
        char         file[UPDATE_FILE_LENGTH + 1];
        if (length < sizeof(line)) {
            memcpy(line, text, length);
            line[length] = '\0';
            int build    = 0;
            if (sscanf(line, "build %9d", &build) == 1) {
                result->build = build;
            } else if (sscanf(line, "%31s %65s %80s", key, hash, file) == 3 && strcmp(key, platform) == 0 &&
                       UpdateManifest__IsHash(hash) && UpdateManifest__IsSafeName(file) &&
                       strlen(file) < UPDATE_FILE_LENGTH) {
                memcpy(result->hash, hash, sizeof(result->hash));
                memcpy(result->file, file, strlen(file) + 1);
                found = true;
            }
        }
        text += length;
        text += strspn(text, "\r\n");
    }
    return found && result->build > 0;
}
