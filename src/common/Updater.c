#include "Updater.h"
#include "../util/Process.h"
#include "Logging.h"
#include "Platform.h"
#include "UpdateManifest.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <sys/stat.h>
#include <windows.h>
// After the one above
#include <shellapi.h>
#else // _WIN32
#include <sys/stat.h>
#endif // _WIN32

#ifndef ABYSS_BUILD_NUMBER
#define ABYSS_BUILD_NUMBER 0 // Made by somebody at home
#endif

// Both can be set to something else to try an update without publishing one
#ifndef ABYSS_UPDATE_URL
#define ABYSS_UPDATE_URL "https://github.com/rromenskyi/AbyssEngine/releases"
#endif
#ifndef ABYSS_UPDATE_PROTOCOL
#define ABYSS_UPDATE_PROTOCOL "=https"
#endif

#if defined(ABYSS_IOS)
#define PLATFORM "" // Only the system can replace apps there
#elif defined(__APPLE__) && defined(__aarch64__)
#define PLATFORM "macos-arm64"
#elif defined(__APPLE__) && defined(__x86_64__)
#define PLATFORM "macos-x64"
#elif defined(__linux__) && defined(__x86_64__)
#define PLATFORM "linux-x64"
#elif defined(_WIN32) && defined(_M_X64)
#define PLATFORM "windows-x64"
#else
#define PLATFORM ""
#endif

// Inside of the archives is a folder with the program
#define ARCHIVE_FOLDER "AbyssEngine"
#ifdef __APPLE__
#define APP_INNER_PATH "/Contents/MacOS/AbyssEngine"
#endif

#define STAGE_NAME      ".abyss-update" // A folder beside the program, so that moving is only renaming
#define MANIFEST_NAME   "update.txt"
#define MANIFEST_LENGTH 4096
#define UPDATE_PATH     4096
#define MAX_FILE_SIZE   "536870912"

static struct {
    SDL_AtomicInt  state;
    SDL_Mutex     *lock; // Held while files are swapped
    UpdateManifest manifest;
    char           manifest_path[UPDATE_PATH];
    char           program[UPDATE_PATH]; // The file to start
    char           target[UPDATE_PATH];  // What is replaced, on macOS the whole app
    char           stage[UPDATE_PATH];
    const char    *error;
} updater;

UpdaterState Updater_GetState(void) { return (UpdaterState)SDL_GetAtomicInt(&updater.state); }

int Updater_GetBuild(void) { return updater.manifest.build; }

int Updater_GetOwnBuild(void) { return ABYSS_BUILD_NUMBER; }

const char *Updater_GetError(void) { return updater.error; }

static int Updater__Fail(const char *error) {
    LOG_ERROR("Update: %s", error);
    updater.error = error;
    SDL_SetAtomicInt(&updater.state, UPDATER_STATE_FAILED);
    return 0;
}

static bool Updater__Download(const char *address, const char *path, const char *seconds) {
    const char *arguments[] = {"curl",
                               "--fail",
                               "--silent",
                               "--show-error",
                               "--location",
                               "--proto",
                               ABYSS_UPDATE_PROTOCOL,
                               "--proto-redir",
                               ABYSS_UPDATE_PROTOCOL,
                               "--connect-timeout",
                               "10",
                               "--max-time",
                               seconds,
                               "--max-filesize",
                               MAX_FILE_SIZE,
                               "--output",
                               path,
                               address,
                               NULL};
    return Process_RunTool(arguments);
}

static void Updater__RemoveStage(void) {
#ifdef _WIN32
    char            list[UPDATE_PATH + 1] = {0}; // Ends with two zeros
    SHFILEOPSTRUCTA operation             = {
                    .wFunc = FO_DELETE, .pFrom = list, .fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT};
    memcpy(list, updater.stage, strlen(updater.stage));
    SHFileOperationA(&operation);
#else  // _WIN32
    const char *arguments[] = {"rm", "-rf", updater.stage, NULL};
    Process_RunTool(arguments);
#endif // _WIN32
}

static bool Updater__CreateFolder(const char *path) {
#ifdef _WIN32
    return _mkdir(path) == 0;
#else  // _WIN32
    return mkdir(path, 0755) == 0;
#endif // _WIN32
}

static bool Updater__Exists(const char *path) {
#ifdef _WIN32
    struct _stat info;
    return _stat(path, &info) == 0;
#else  // _WIN32
    struct stat info;
    return stat(path, &info) == 0;
#endif // _WIN32
}

static bool Updater__FindPaths(void) {
    if (!Process_GetOwnPath(updater.program, sizeof(updater.program))) {
        return false;
    }
    snprintf(updater.target, sizeof(updater.target), "%s", updater.program);
#ifdef __APPLE__
    const size_t length = strlen(updater.target);
    const size_t inner  = strlen(APP_INNER_PATH);
    if (length <= inner || strcmp(&updater.target[length - inner], APP_INNER_PATH) != 0) {
        return false;
    }
    updater.target[length - inner] = '\0';
#endif // __APPLE__
    const char *slash = strrchr(updater.target, '/');
#ifdef _WIN32
    slash = strrchr(updater.target, '\\');
#endif // _WIN32
    const int folder = slash == NULL ? 0 : (int)(slash + 1 - updater.target);
    return folder > 0 && (size_t)snprintf(updater.stage, sizeof(updater.stage), "%.*s%s", folder, updater.target,
                                          STAGE_NAME) < sizeof(updater.stage);
}

static int Updater__Check(void *unused) {
    (void)unused;
    if (Updater__Exists(updater.stage)) {
        Updater__RemoveStage(); // What the last update left, now that the new build has started
    }
    if (!Updater__Download(ABYSS_UPDATE_URL "/latest/download/manifest.txt", updater.manifest_path, "30")) {
        LOG_WARN("Could not look for a new build");
        return 0;
    }
    char  text[MANIFEST_LENGTH] = {0};
    FILE *file                  = fopen(updater.manifest_path, "rb");
    if (file != NULL) {
        text[fread(text, 1, sizeof(text) - 1, file)] = '\0';
        fclose(file);
    }
    remove(updater.manifest_path);
    if (UpdateManifest_Parse(&updater.manifest, text, PLATFORM) && updater.manifest.build > ABYSS_BUILD_NUMBER) {
        LOG_INFO("Build %d can be installed", updater.manifest.build);
        SDL_SetAtomicInt(&updater.state, UPDATER_STATE_AVAILABLE);
    }
    return 0;
}

static int Updater__InstallNow(void *unused) {
    (void)unused;
    char        address[512];
    char        archive[UPDATE_PATH + 128];
    char        fresh[UPDATE_PATH + 128];
    char        old[UPDATE_PATH + 128];
    char        hash[SHA256_TEXT_LENGTH + 1];
    const char *name = strrchr(updater.target, '/');
#ifdef _WIN32
    name = strrchr(updater.target, '\\');
#endif // _WIN32
#ifdef __APPLE__
    const char *packed = "AbyssEngine.app"; // The user may have renamed the installed one
#elif defined(_WIN32)
    const char *packed = "AbyssEngine.exe";
#else
    const char *packed = "AbyssEngine";
#endif
    snprintf(address, sizeof(address), "%s/download/build-%d/%s", ABYSS_UPDATE_URL, updater.manifest.build,
             updater.manifest.file);
    snprintf(archive, sizeof(archive), "%s/%s", updater.stage, updater.manifest.file);
    snprintf(fresh, sizeof(fresh), "%s/%s/%s", updater.stage, ARCHIVE_FOLDER, packed);
    snprintf(old, sizeof(old), "%s/old-%s", updater.stage, name + 1);
    if (Updater__Exists(updater.stage)) {
        Updater__RemoveStage();
    }
    if (!Updater__CreateFolder(updater.stage)) {
        return Updater__Fail("The folder of the program cannot be changed. Move the program to another one");
    }
    const char *extract[] = {"tar", "-xf", archive, "-C", updater.stage, NULL};
    const char *error     = NULL;
    if (!Updater__Download(address, archive, "1800")) {
        error = "The new build could not be downloaded";
    } else if (!Sha256_HashFile(archive, hash) || strcmp(hash, updater.manifest.hash) != 0) {
        error = "The downloaded file is damaged";
    } else if (!Process_RunTool(extract) || !Updater__Exists(fresh)) {
        error = "The downloaded file could not be unpacked";
    } else {
        SDL_LockMutex(updater.lock);
        if (rename(updater.target, old) != 0) {
            error = "The old build cannot be replaced";
        } else if (rename(fresh, updater.target) != 0) {
            error = "The old build cannot be replaced";
            if (rename(old, updater.target) != 0) {
                LOG_ERROR("Update: the old build is now at '%s'", old);
                SDL_UnlockMutex(updater.lock);
                return Updater__Fail("The update failed, and the program has to be installed again");
            }
        }
        SDL_UnlockMutex(updater.lock);
    }
    if (error != NULL) {
        Updater__RemoveStage();
        return Updater__Fail(error);
    }
    LOG_INFO("Build %d is installed", updater.manifest.build);
    SDL_SetAtomicInt(&updater.state, UPDATER_STATE_READY);
    return 0;
}

static void Updater__Run(SDL_ThreadFunction function, const char *name) {
    SDL_Thread *thread = SDL_CreateThread(function, name, NULL);
    if (thread == NULL) {
        LOG_WARN("Update: %s", SDL_GetError());
        SDL_SetAtomicInt(&updater.state, UPDATER_STATE_NONE);
        return;
    }
    SDL_DetachThread(thread);
}

void Updater_Start(const char *directory) {
    if (ABYSS_BUILD_NUMBER == 0 || PLATFORM[0] == '\0' || updater.lock != NULL || !Updater__FindPaths()) {
        return;
    }
    snprintf(updater.manifest_path, sizeof(updater.manifest_path), "%s/%s", directory, MANIFEST_NAME);
    updater.lock = SDL_CreateMutex();
    FAIL_IF_NULL(updater.lock);
    Updater__Run(Updater__Check, "UpdateCheck");
}

void Updater_Install(void) {
    if (Updater_GetState() == UPDATER_STATE_AVAILABLE || Updater_GetState() == UPDATER_STATE_FAILED) {
        SDL_SetAtomicInt(&updater.state, UPDATER_STATE_INSTALLING);
        Updater__Run(Updater__InstallNow, "UpdateInstall");
    }
}

void Updater_Finish(char **arguments) {
    if (updater.lock == NULL) {
        return;
    }
    SDL_LockMutex(updater.lock); // Never leave with half of the files, and never let go of it
    if (Updater_GetState() == UPDATER_STATE_READY && !Process_Replace(updater.program, arguments)) {
        LOG_ERROR("The new build could not be started");
    }
}
