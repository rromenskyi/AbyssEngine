#include "GameFolder.h"
#include "Logging.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#else // _WIN32
#include <dirent.h>
#endif // _WIN32

#define MAX_PATH_LENGTH 4096
#define MAX_BASE_PATH   3800 // Leaves room for the names of the archives, and for the key in the file

static const char *const archive_names[GAME_ARCHIVE_COUNT] = {
    "d2exp.mpq",  "d2xmusic.mpq", "d2xtalk.mpq", "d2xvideo.mpq", // The expansion, it replaces files of the game
    "d2data.mpq", "d2char.mpq",   "d2music.mpq", "d2sfx.mpq",    "d2video.mpq", "d2speech.mpq"};
#define EXPANSION_ARCHIVE_COUNT 4

static bool GameFolder__IsSameName(const char *a, const char *b) {
    while (*a != '\0' && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
    return *a == *b;
}

static bool GameFolder__IsArchive(const char *path, const char *name) {
    char full[MAX_PATH_LENGTH];
    char start[4] = {0};
    if ((size_t)snprintf(full, sizeof(full), "%s/%s", path, name) >= sizeof(full)) {
        return false;
    }
    FILE *file = fopen(full, "rb");
    if (file == NULL) {
        return false;
    }
    const size_t count = fread(start, 1, sizeof(start), file);
    fclose(file);
    return count == sizeof(start) && memcmp(start, "MPQ\x1A", sizeof(start)) == 0;
}

static void GameFolder__AddFile(GameFolder *folder, const char *path, const char *name, bool *remaster) {
    *remaster |= GameFolder__IsSameName(name, "D2R.exe");
    for (int i = 0; i < GAME_ARCHIVE_COUNT; i++) {
        if (GameFolder__IsSameName(name, archive_names[i]) && GameFolder__IsArchive(path, name)) {
            snprintf(folder->archives[i], sizeof(folder->archives[i]), "%s", name);
            folder->found[i] = true;
        }
    }
}

void GameFolder_Read(GameFolder *result, const char *path) {
    memset(result, 0, sizeof(*result));
    bool remaster = false;
#ifdef _WIN32
    char               pattern[MAX_PATH_LENGTH];
    struct _finddata_t entry;
    snprintf(pattern, sizeof(pattern), "%s/*", path);
    const intptr_t handle = _findfirst(pattern, &entry);
    if (handle != -1) {
        do {
            GameFolder__AddFile(result, path, entry.name, &remaster);
        } while (_findnext(handle, &entry) == 0);
        _findclose(handle);
    }
#else  // _WIN32
    DIR *directory = opendir(path);
    if (directory != NULL) {
        const struct dirent *entry;
        while ((entry = readdir(directory)) != NULL) {
            GameFolder__AddFile(result, path, entry->d_name, &remaster);
        }
        closedir(directory);
    }
#endif // _WIN32
    int expansion = 0;
    int game      = 0;
    for (int i = 0; i < GAME_ARCHIVE_COUNT; i++) {
        *(i < EXPANSION_ARCHIVE_COUNT ? &expansion : &game) += result->found[i];
        if (!result->found[i]) {
            snprintf(result->archives[i], sizeof(result->archives[i]), "%s", archive_names[i]);
        }
    }
    result->state = expansion + game == GAME_ARCHIVE_COUNT ? GAME_FOLDER_STATE_COMPLETE
                    : expansion + game == 0 ? (remaster ? GAME_FOLDER_STATE_REMASTER : GAME_FOLDER_STATE_EMPTY)
                    : expansion == 0        ? GAME_FOLDER_STATE_NO_EXPANSION
                                            : GAME_FOLDER_STATE_INCOMPLETE;
}

static bool GameFolder__IsPrefix(const char *line, const char *prefix) {
    return strncmp(line, prefix, strlen(prefix)) == 0;
}

char *GameFolder_CreateConfiguration(const GameFolder *folder, const char *path, const char *template_text) {
    const size_t length = strlen(path);
    // A "#" starts a comment there
    if (length == 0 || length > MAX_BASE_PATH || strpbrk(path, "#\r\n") != NULL) {
        return NULL;
    }
    const size_t size   = strlen(template_text) + length + (GAME_ARCHIVE_COUNT * GAME_ARCHIVE_LENGTH) + 64;
    char        *result = malloc(size);
    FAIL_IF_NULL(result);
    size_t used = 0;
    while (*template_text != '\0') {
        const size_t line = strcspn(template_text, "\n");
        if (GameFolder__IsPrefix(template_text, "[MPQs]")) {
            break; // The list is the last part
        }
        if (GameFolder__IsPrefix(template_text, "BasePath")) {
            const bool closed = path[length - 1] == '/' || path[length - 1] == '\\';
            used += (size_t)snprintf(&result[used], size - used, "BasePath = %s%s\n", path, closed ? "" : "/");
        } else {
            used += (size_t)snprintf(&result[used], size - used, "%.*s\n", (int)line, template_text);
        }
        template_text += line + (template_text[line] == '\n');
    }
    used += (size_t)snprintf(&result[used], size - used, "[MPQs]\n");
    for (int i = 0; i < GAME_ARCHIVE_COUNT; i++) {
        used += (size_t)snprintf(&result[used], size - used, "%s\n", folder->archives[i]);
    }
    return result;
}
