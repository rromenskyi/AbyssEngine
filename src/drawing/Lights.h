#ifndef ABYSS_LIGHTS_H
#define ABYSS_LIGHTS_H

// Makes everything that was drawn dark, except for the places around lights. Positions and sizes are in pixels of the
// game.
typedef struct Lights Lights;

Lights *Lights_Create(void);
void    Lights_Destroy(Lights **lights);
void    Lights_Begin(Lights *lights, float brightness); // Of the places without a light, from 0 to 1
void    Lights_Add(Lights *lights, int x, int y, int radius, float strength);
void    Lights_End(Lights *lights); // Darkens the picture

// A ray that falls from above to a place on the ground, on top of everything that was drawn. The strength goes from 0
// to 1.
void Lights_DrawRay(int x, int y, float strength);

#endif // ABYSS_LIGHTS_H
