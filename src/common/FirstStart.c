#include "FirstStart.h"
#include "../util/Process.h"
#include "ConfigurationTemplate.h"
#include "GameFolder.h"
#include "Logging.h"
#include "Platform.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
// After the one above
#include <shlobj.h>
#else // _WIN32
#include <sys/stat.h>
#endif // _WIN32

#define HELP_ADDRESS "https://github.com/rromenskyi/AbyssEngine#absolutely-no-piracy"
#define PATH_LENGTH  4096
#define TEXT_LENGTH  2048
#ifdef ABYSS_IOS
#define MAX_CONFIGURATION 65536
#endif

#ifdef ABYSS_IOS
#define EXPLANATION                                                                                                    \
    "You need your own copy of Diablo II with the expansion Lord of Destruction, installed on a computer with "        \
    "Windows. Diablo II: Resurrected is a different game, its files do not work.\n\n"                                  \
    "Copy the folder \"Diablo II\" to this iPad: connect it to a Mac, select it in the Finder, open Files, and drag "  \
    "the folder to Abyss Engine. Or use the app Files: On My iPad, Abyss Engine. Then tap \"Check again\"."
#define CHOOSE_TEXT "Check again"
#else // ABYSS_IOS
#define EXPLANATION                                                                                                    \
    "You need your own copy of Diablo II and of the expansion Lord of Destruction, both of them. "                     \
    "Diablo II: Resurrected is a different game, its files do not work.\n\n"                                           \
    "If you have the game: install it with the expansion. Its installer is made for Windows. For another system, "     \
    "install it on a computer with Windows, and copy the whole folder \"Diablo II\" to this one. It contains files "   \
    "like d2data.mpq and d2exp.mpq.\n\n"                                                                               \
    "If you do not have it: Blizzard still sells the classic games. \"How to buy\" opens a page with the details."
#define CHOOSE_TEXT "Choose folder..."
#endif // ABYSS_IOS

typedef enum Answer { ANSWER_QUIT, ANSWER_HELP, ANSWER_CHOOSE, ANSWER_USE } Answer;

static Answer FirstStart__Ask(const char *text, bool usable) {
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,              ANSWER_QUIT,   "Quit"           },
        {0,                                                    ANSWER_HELP,   "How to buy"     },
        {usable ? 0 : SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, ANSWER_CHOOSE, CHOOSE_TEXT      },
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT,              ANSWER_USE,    "Use this folder"}
    };
    const SDL_MessageBoxData box    = {.flags      = SDL_MESSAGEBOX_INFORMATION,
                                       .title      = "Abyss Engine: where is Diablo II?",
                                       .message    = text,
                                       .numbuttons = usable ? 4 : 3,
                                       .buttons    = buttons};
    int                      answer = ANSWER_QUIT;
    if (!SDL_ShowMessageBox(&box, &answer)) {
        LOG_ERROR("%s", SDL_GetError());
        return ANSWER_QUIT;
    }
    return answer < 0 ? ANSWER_QUIT : (Answer)answer;
}

// Returns false if nothing was chosen
static bool FirstStart__ChooseFolder(char *path, size_t size) {
#ifdef _WIN32
    BROWSEINFOA   info = {.lpszTitle = "Choose the folder \"Diablo II\"",
                          .ulFlags   = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE};
    char          chosen[MAX_PATH];
    const HRESULT com    = CoInitialize(NULL);
    LPITEMIDLIST  item   = SHBrowseForFolderA(&info);
    const bool    result = item != NULL && SHGetPathFromIDListA(item, chosen);
    CoTaskMemFree(item);
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return result && (size_t)snprintf(path, size, "%s", chosen) < size;
#elif defined(ABYSS_IOS)
    (void)path;
    (void)size;
    return false; // There is only one place where it can be
#elif defined(__APPLE__)
    const char *arguments[] = {"osascript",
                               "-e",
                               "activate",
                               "-e",
                               "POSIX path of (choose folder with prompt \"Choose the folder \\\"Diablo II\\\"\")",
                               NULL};
    return Process_ReadTool(arguments, path, size);
#else
    const char *zenity[]  = {"zenity", "--file-selection", "--directory", "--title=Choose the folder \"Diablo II\"",
                             NULL};
    const char *kdialog[] = {"kdialog", "--getexistingdirectory", NULL};
    if (Process_IsInstalled(zenity[0])) {
        return Process_ReadTool(zenity, path, size);
    }
    if (!Process_IsInstalled(kdialog[0])) {
        SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR, "Abyss Engine",
            "Install \"zenity\" or \"kdialog\" to choose a folder here, or write abyss.ini yourself. "
            "The README explains how.",
            NULL);
        return false;
    }
    return Process_ReadTool(kdialog, path, size);
#endif
}

// Where the installer puts it, or where people like to copy it to
static bool FirstStart__FindFolder(char *path, size_t size) {
#ifdef _WIN32
    DWORD length = (DWORD)size;
    if (RegGetValueA(HKEY_CURRENT_USER, "Software\\Blizzard Entertainment\\Diablo II", "InstallPath", RRF_RT_REG_SZ,
                     NULL, path, &length) == ERROR_SUCCESS) {
        GameFolder folder;
        GameFolder_Read(&folder, path);
        if (folder.state == GAME_FOLDER_STATE_COMPLETE) {
            return true;
        }
    }
    static const char *const places[] = {"C:/Program Files (x86)/Diablo II", "C:/Program Files/Diablo II",
                                         "C:/Games/Diablo II", "C:/Diablo II"};
    const char              *home     = "";
#else // _WIN32
#ifdef ABYSS_IOS
    static const char *const places[] = {"/Documents", "/Documents/Diablo II"};
#else
    static const char *const places[] = {"/Games/Diablo II", "/Diablo II", "/Documents/Diablo II",
                                         "/.wine/drive_c/Program Files (x86)/Diablo II"};
#endif
    const char *home = getenv("HOME");
#endif // _WIN32
    for (size_t i = 0; home != NULL && i < sizeof(places) / sizeof(places[0]); i++) {
        GameFolder folder;
        snprintf(path, size, "%s%s", home, places[i]);
        GameFolder_Read(&folder, path);
        if (folder.state == GAME_FOLDER_STATE_COMPLETE) {
            return true;
        }
    }
    return false;
}

static void FirstStart__Describe(char *text, size_t size, const GameFolder *folder, const char *path) {
    size_t used;
    switch (folder->state) {
    case GAME_FOLDER_STATE_NO_EXPANSION:
        snprintf(text, size,
                 "This is Diablo II without the expansion:\n%s\n\nInstall Lord of Destruction as well.\n\n%s", path,
                 EXPLANATION);
        break;
    case GAME_FOLDER_STATE_REMASTER:
        snprintf(text, size, "This is Diablo II: Resurrected:\n%s\n\n%s", path, EXPLANATION);
        break;
    case GAME_FOLDER_STATE_INCOMPLETE:
        used = (size_t)snprintf(text, size, "These files are missing or damaged in\n%s\n\n", path);
        for (int i = 0; i < GAME_ARCHIVE_COUNT && used < size; i++) {
            if (!folder->found[i]) {
                used += (size_t)snprintf(&text[used], size - used, "%s  ", folder->archives[i]);
            }
        }
        if (used < size) {
            snprintf(&text[used], size - used, "\n\nDo a full installation, and copy the whole folder.");
        }
        break;
    default:
        snprintf(text, size, "There are no files of Diablo II in\n%s\n\n%s", path, EXPLANATION);
        break;
    }
}

static void FirstStart__CreateFolders(const char *path) {
    char folder[PATH_LENGTH];
    snprintf(folder, sizeof(folder), "%s", path);
    for (char *ch = folder + 1; *ch != '\0'; ch++) {
        if (*ch == '/' || *ch == '\\') {
            const char separator = *ch;
            *ch                  = '\0';
#ifdef _WIN32
            _mkdir(folder);
#else  // _WIN32
            mkdir(folder, 0755);
#endif // _WIN32
            *ch = separator;
        }
    }
}

static bool FirstStart__Write(const char *config_path, const char *text) {
    FirstStart__CreateFolders(config_path);
    FILE *file = fopen(config_path, "wb");
    if (file == NULL) {
        return false;
    }
    const size_t length = strlen(text);
    const bool   result = fwrite(text, 1, length, file) == length;
    if (fclose(file) != 0 || !result) {
        remove(config_path); // Half of a file would never be asked for again
        return false;
    }
    return true;
}

#ifdef ABYSS_IOS
// The folder of the app gets another name with every new version
static bool FirstStart__UpdatePath(const char *config_path) {
    static char old[MAX_CONFIGURATION];
    char        path[PATH_LENGTH];
    GameFolder  folder;
    if (!FirstStart__FindFolder(path, sizeof(path))) {
        remove(config_path);
        return FirstStart_Run(config_path);
    }
    FILE *file = fopen(config_path, "rb");
    if (file == NULL) {
        return false;
    }
    old[fread(old, 1, sizeof(old) - 1, file)] = '\0';
    fclose(file);
    GameFolder_Read(&folder, path);
    char      *text   = GameFolder_CreateConfiguration(&folder, path, old);
    const bool result = text != NULL && FirstStart__Write(config_path, text);
    free(text);
    return result;
}
#endif // ABYSS_IOS

bool FirstStart_Run(const char *config_path) {
    char  path[PATH_LENGTH] = {0};
    FILE *existing          = fopen(config_path, "rb");
    if (existing != NULL) {
        fclose(existing);
#ifdef ABYSS_IOS
        return FirstStart__UpdatePath(config_path);
#else
        return true;
#endif
    }
    char text[PATH_LENGTH + TEXT_LENGTH];
    bool usable = FirstStart__FindFolder(path, sizeof(path));
    if (usable) {
        snprintf(text, sizeof(text), "Welcome! Diablo II with Lord of Destruction was found here:\n%s", path);
    } else {
        snprintf(text, sizeof(text), "Welcome! Please show me the folder with Diablo II.\n\n%s", EXPLANATION);
    }
    while (true) {
        GameFolder folder;
#ifdef ABYSS_IOS
        const Answer answer = usable ? ANSWER_USE : FirstStart__Ask(text, false); // There is nothing to choose
#else
        const Answer answer = FirstStart__Ask(text, usable);
#endif
        if (answer == ANSWER_QUIT) {
            return false;
        }
        if (answer == ANSWER_HELP) {
            SDL_OpenURL(HELP_ADDRESS);
            continue;
        }
        if (answer == ANSWER_CHOOSE) {
            char chosen[PATH_LENGTH];
#ifdef ABYSS_IOS
            FirstStart__FindFolder(chosen, sizeof(chosen)); // Otherwise the last place it looked at
#else
            if (!FirstStart__ChooseFolder(chosen, sizeof(chosen))) {
                continue;
            }
#endif
            snprintf(path, sizeof(path), "%s", chosen);
        }
        GameFolder_Read(&folder, path);
        usable = false;
        if (folder.state != GAME_FOLDER_STATE_COMPLETE) {
            FirstStart__Describe(text, sizeof(text), &folder, path);
            continue;
        }
        char *content = GameFolder_CreateConfiguration(&folder, path, configuration_template);
        if (content == NULL) {
            snprintf(text, sizeof(text),
                     "The path of the folder is too long or contains a \"#\". Please move or rename it:\n%s", path);
            continue;
        }
        const bool written = FirstStart__Write(config_path, content);
        free(content);
        if (!written) {
            LOG_FATAL("Could not write '%s'!", config_path);
        }
        LOG_INFO("The game is in '%s'", path);
        return true;
    }
}
