#undef NDEBUG
#include "../src/common/GameFolder.h"
#include "../src/common/Logging.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_FOLDER(path) _mkdir(path)
#else // _WIN32
#include <sys/stat.h>
#define MAKE_FOLDER(path) mkdir(path, 0755)
#endif // _WIN32

// The real one shows a window
void Log_Message(enum LogLevel level, const char *file, int line, const char *format, ...) {
    (void)level;
    (void)file;
    (void)line;
    (void)format;
}

#define FOLDER "game_folder_test_files"

static const char *const names[] = {"D2DATA.MPQ",  "d2char.mpq",   "D2music.mpq", "d2sfx.mpq",
                                    "d2video.mpq", "d2speech.mpq", "D2EXP.mpq",   "d2xmusic.mpq",
                                    "d2xtalk.mpq", "d2xvideo.mpq", "D2R.exe"};

static void write_file(const char *name, const char *content) {
    char path[256];
    snprintf(path, sizeof(path), FOLDER "/%s", name);
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    fputs(content, file);
    fclose(file);
}

static void remove_files(void) {
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        char path[256];
        snprintf(path, sizeof(path), FOLDER "/%s", names[i]);
        remove(path);
    }
}

static GameFolderState read_state(GameFolder *folder) {
    GameFolder_Read(folder, FOLDER);
    return folder->state;
}

int main(void) {
    static const char template_text[] = "[General]\nBasePath = /nowhere/\n# Note\nLocale = latin\n\n[MPQs]\nold.mpq\n";
    GameFolder        folder;
    MAKE_FOLDER(FOLDER);
    remove_files();
    assert(read_state(&folder) == GAME_FOLDER_STATE_EMPTY);
    write_file("D2R.exe", "");
    assert(read_state(&folder) == GAME_FOLDER_STATE_REMASTER);
    for (int i = 0; i < 6; i++) {
        write_file(names[i], "MPQ\x1A more");
    }
    assert(read_state(&folder) == GAME_FOLDER_STATE_NO_EXPANSION);
    for (int i = 6; i < 10; i++) {
        write_file(names[i], i == 9 ? "broken" : "MPQ\x1A more");
    }
    assert(read_state(&folder) == GAME_FOLDER_STATE_INCOMPLETE);
    assert(folder.found[0] && !folder.found[3] && strcmp(folder.archives[3], "d2xvideo.mpq") == 0);
    write_file(names[9], "MPQ\x1A more");
    assert(read_state(&folder) == GAME_FOLDER_STATE_COMPLETE);

    char *text = GameFolder_CreateConfiguration(&folder, "/my games/Diablo II", template_text);
    assert(strcmp(text, "[General]\nBasePath = /my games/Diablo II/\n# Note\nLocale = latin\n\n[MPQs]\n"
                        "D2EXP.mpq\nd2xmusic.mpq\nd2xtalk.mpq\nd2xvideo.mpq\nD2DATA.MPQ\nd2char.mpq\nD2music.mpq\n"
                        "d2sfx.mpq\nd2video.mpq\nd2speech.mpq\n") == 0);
    free(text);
    text = GameFolder_CreateConfiguration(&folder, "C:\\Diablo II\\", template_text);
    assert(strstr(text, "BasePath = C:\\Diablo II\\\n") != NULL);
    free(text);
    assert(GameFolder_CreateConfiguration(&folder, "/games/#1", template_text) == NULL);
    assert(GameFolder_CreateConfiguration(&folder, "", template_text) == NULL);
    remove_files();
    remove(FOLDER);
    GameFolder_Read(&folder, FOLDER);
    assert(folder.state == GAME_FOLDER_STATE_EMPTY);
    return 0;
}
