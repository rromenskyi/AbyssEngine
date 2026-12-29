#ifndef ABYSS_CONFIG_H
#define ABYSS_CONFIG_H

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

void        AbyssConfiguration_LoadSingleton(const char *file_path);
void        AbyssConfiguration_DestroySingleton(void);
void        AbyssConfiguration_AddMpq(const char *mpq_file);
const char *AbyssConfiguration_GetLocale(void);
bool        AbyssConfiguration_GetCheckForUpdates(void);
size_t      AbyssConfiguration_GetMpqCount(void);
const char *AbyssConfiguration_GetMpqFileName(size_t index);
float       AbyssConfiguration_GetInitialScale(void);
const char *AbyssConfiguration_GetScaleQuality(void);
float       AbyssConfiguration_GetSharpness(void); // Of the whole picture when it is stretched, from 0 to 1
bool        AbyssConfiguration_GetFullScreen(void);
float       AbyssConfiguration_GetTextureBlur(void);  // Of the map and the characters, from 0 to 1
bool        AbyssConfiguration_GetFineTextures(void); // Images are enlarged with sharp outlines
bool        AbyssConfiguration_GetSmoothing(void);    // Of the whole picture when the window is stretched
void        AbyssConfiguration_SetFullScreen(bool fullscreen);
float       AbyssConfiguration_GetMasterVolume(void);
float       AbyssConfiguration_GetMusicVolume(void);
float       AbyssConfiguration_GetSfxVolume(void);
float       AbyssConfiguration_GetUiVolume(void);

#endif // ABYSS_CONFIG_H
