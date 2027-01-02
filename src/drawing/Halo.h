#ifndef ABYSS_HALO_H
#define ABYSS_HALO_H

#include <stdbool.h>
#include <stdint.h>

// What circles around somebody as long as a skill works: one half is behind the body, the other one in front of it
typedef struct Halo Halo;

// The names are those of images in the folder of overlays. The first one is shown once, when the skill begins.
Halo *Halo_Create(const char *start, const char *back, const char *front, const char *palette_name);
void  Halo_Destroy(Halo **halo);
void  Halo_Update(Halo *halo, bool active, uint64_t delta);
void  Halo_DrawBack(const Halo *halo, int x, int y); // For the same position as the character
void  Halo_DrawFront(const Halo *halo, int x, int y);

#endif // ABYSS_HALO_H
