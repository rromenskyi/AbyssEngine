#ifndef ABYSS_CHARACTER_PANEL_H
#define ABYSS_CHARACTER_PANEL_H

#include "../common/HeroSave.h"
#include "Sprite.h"

// The panel with the attributes of the hero
typedef struct CharacterPanel CharacterPanel;

typedef struct DamageRange {
    char   skill[48];
    double min;
    double max;
    int    attack_rating; // Zero if the skill always hits
} DamageRange;

typedef struct CharacterView {
    const char *name;
    HeroClass   hero_class;
    int         level;
    int64_t     experience;
    int64_t     next_level; // INT64_MAX if there is none
    int         attributes[HERO_ATTRIBUTE_COUNT];
    int         points;     // To spend
    DamageRange damages[2]; // Of the skills on the left and on the right
    int         defense;
    int         stamina;
    int         max_stamina;
    int         life;
    int         max_life;
    int         mana;
    int         max_mana;
    int         resistances[4]; // Fire, cold, lightning and poison
} CharacterView;

CharacterPanel *CharacterPanel_Create(int x, int y, const char *palette_name);
void            CharacterPanel_Destroy(CharacterPanel **panel);
SDL_Rect        CharacterPanel_GetCloseArea(const CharacterPanel *panel);

// Returns the attribute whose button is at a position, or HERO_ATTRIBUTE_COUNT
HeroAttribute CharacterPanel_FindButton(const CharacterPanel *panel, int x, int y);
void          CharacterPanel_Draw(const CharacterPanel *panel, const CharacterView *view, const Sprite *point_buttons);

#endif // ABYSS_CHARACTER_PANEL_H
