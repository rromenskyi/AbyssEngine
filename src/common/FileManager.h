#ifndef ABYSS_FILEMAN_H
#define ABYSS_FILEMAN_H

#include "../types/MPQ.h"
#include "MpqStream.h"

void       FileManager_CreateSingleton(void);
void       FileManager_DestroySingleton(void);
void       FileManager_AddMpq(const char *mpq_path);
bool       FileManager_FileExists(const char *file_path);
MpqStream *FileManager_OpenFile(const char *file_path);
uint8_t   *FileManager_ReadFile(const char *file_path, size_t *size); // Free the result with free()

#endif // ABYSS_FILEMAN_H
