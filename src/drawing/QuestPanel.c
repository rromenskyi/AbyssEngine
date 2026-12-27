#include "QuestPanel.h"
#include "../common/GameText.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/TextLines.h"
#include "Label.h"
#include "Sprite.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH         320
#define QUEST_COUNT   6
#define COLUMNS       3
#define ACT_COUNT     5
#define TAB_WIDTH     63
#define SOCKET_X      15 // Of the first one, relative to the panel
#define SOCKET_Y      34
#define SOCKET_WIDTH  80
#define SOCKET_HEIGHT 95
#define SOCKET_PITCH  105
#define IMAGE_OFFSET  4
#define TITLE_Y       234
#define TEXT_X        14
#define TEXT_Y        262
#define TEXT_ROWS     6
#define TEXT_COLUMNS  36
#define ROW_HEIGHT    18
#define RAVEN_INDEX   1 // Their places in the list
#define CAIN_INDEX    3
#define FRAME_ACTIVE  0
#define FRAME_DONE    24
#define FRAME_LOCKED  26

struct QuestPanel {
    int     x;
    int     y;
    int     selected;
    Sprite *background;
    Sprite *socket;
    Sprite *tabs;
    Sprite *images[QUEST_COUNT];
    Label  *title;
    Label  *lines[TEXT_ROWS];
};

static Sprite *QuestPanel__CreateSprite(const char *path, const char *palette_name) {
    Sprite *result = Sprite_Create(path, palette_name);
    Sprite_SetBlendMode(result, SDL_BLENDMODE_BLEND);
    return result;
}

QuestPanel *QuestPanel_Create(int x, int y, const char *palette_name) {
    QuestPanel *result = calloc(1, sizeof(QuestPanel));
    FAIL_IF_NULL(result);
    result->x          = x;
    result->y          = y;
    result->background = QuestPanel__CreateSprite(PANEL_QUEST_BACK, palette_name);
    result->socket     = QuestPanel__CreateSprite(PANEL_QUEST_SOCKET, palette_name);
    result->tabs       = QuestPanel__CreateSprite(PANEL_QUEST_TABS, palette_name);
    for (int i = 0; i < QUEST_COUNT; i++) {
        char path[64];
        snprintf(path, sizeof(path), PANEL_QUEST_IMAGE, i + 1);
        result->images[i] = QuestPanel__CreateSprite(path, palette_name);
    }
    result->title = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->title, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetColor(result->title, 0xC8, 0xB0, 0x70, 0xFF);
    for (int i = 0; i < TEXT_ROWS; i++) {
        result->lines[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    }
    return result;
}

void QuestPanel_Destroy(QuestPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    Sprite_Destroy(&(*panel)->background);
    Sprite_Destroy(&(*panel)->socket);
    Sprite_Destroy(&(*panel)->tabs);
    for (int i = 0; i < QUEST_COUNT; i++) {
        Sprite_Destroy(&(*panel)->images[i]);
    }
    Label_Destroy(&(*panel)->title);
    for (int i = 0; i < TEXT_ROWS; i++) {
        Label_Destroy(&(*panel)->lines[i]);
    }
    free(*panel);
    *panel = NULL;
}

static SDL_Rect QuestPanel__GetSocket(const QuestPanel *panel, int quest) {
    return (SDL_Rect){panel->x + SOCKET_X + (quest % COLUMNS * SOCKET_PITCH),
                      panel->y + SOCKET_Y + (quest / COLUMNS * SOCKET_HEIGHT), SOCKET_WIDTH, SOCKET_HEIGHT};
}

void QuestPanel_Click(QuestPanel *panel, int x, int y) {
    const SDL_Point point = {x, y};
    for (int i = 0; i < QUEST_COUNT; i++) {
        const SDL_Rect socket = QuestPanel__GetSocket(panel, i);
        if (SDL_PointInRect(&point, &socket)) {
            panel->selected = i;
        }
    }
}

void QuestPanel_DescribeMonsters(int monsters_left, char *text, size_t size) {
    if (monsters_left == 1) {
        snprintf(text, size, "%s", GameText_Get("qstsa1q140", "One monster left."));
    } else {
        snprintf(text, size, "%s%d", GameText_Get("qstsa1q14", "Monsters remaining: "), monsters_left);
    }
}

static void QuestPanel__DescribeDen(const HeroSave *hero, int monsters_left, char *text, size_t size) {
    char left[64] = "";
    switch (hero->den_quest) {
    case DEN_QUEST_GIVEN:
        snprintf(text, size, "%s", GameText_Get("qstsa1q11", "Look for the Den in the wilderness."));
        break;
    case DEN_QUEST_ENTERED:
        if (monsters_left != UNKNOWN_MONSTER_COUNT) {
            QuestPanel_DescribeMonsters(monsters_left, left, sizeof(left));
        }
        snprintf(text, size, "%s\n%s", GameText_Get("qstsa1q12", "Kill all the monsters in the Den."), left);
        break;
    case DEN_QUEST_CLEARED:
        snprintf(text, size, "%s", GameText_Get("qstsa1q15", "Return to Akara for a reward."));
        break;
    case DEN_QUEST_REWARDED:
        snprintf(text, size, "%s\n \nSkill points: %d. Press S to spend them.",
                 GameText_Get("qstsComplete", "Quest completed."), hero->skill_points);
        break;
    default:
        snprintf(text, size, "Talk to Akara in the Rogue Encampment.");
        break;
    }
}

static void QuestPanel__DescribeRaven(const HeroSave *hero, char *text, size_t size) {
    static const char *const keys[RAVEN_QUEST_COUNT] = {[RAVEN_QUEST_GIVEN]    = "qstsa1q21",
                                                        [RAVEN_QUEST_ENTERED]  = "qstsa1q22",
                                                        [RAVEN_QUEST_KILLED]   = "qstsa1q23",
                                                        [RAVEN_QUEST_REWARDED] = "qstsComplete"};
    if (keys[hero->raven_quest] != NULL) {
        snprintf(text, size, "%s", GameText_Get(keys[hero->raven_quest], "Kill Blood Raven."));
    } else if (hero->den_quest == DEN_QUEST_REWARDED) {
        snprintf(text, size, "Talk to Kashya in the Rogue Encampment.");
    } else {
        snprintf(text, size, "Help Akara with the Den of Evil first.");
    }
}

const char *QuestPanel_GetStoneName(int stone) {
    static const char *const names[CAIRN_STONES] = {"Alpha", "Beta", "Gamma", "Delta", "Lambda"};
    return names[stone];
}

static void QuestPanel__DescribeCain(const HeroSave *hero, const int order[CAIRN_STONES], char *text, size_t size) {
    static const char *const keys[CAIN_QUEST_COUNT] = {
        [CAIN_QUEST_GIVEN] = "qstsa1q41",  [CAIN_QUEST_SCROLL] = "qstsa1q42",   [CAIN_QUEST_KEY] = "qstsa1q43",
        [CAIN_QUEST_OPENED] = "qstsa1q44", [CAIN_QUEST_RESCUED] = "qstsa1q46b", [CAIN_QUEST_REWARDED] = "qstsComplete"};
    if (keys[hero->cain_quest] == NULL) {
        snprintf(text, size, "Help Akara with the Den of Evil first.");
        return;
    }
    size_t length = 0;
    if (hero->cain_quest == CAIN_QUEST_KEY) {
        for (int i = 0; i < CAIRN_STONES; i++) {
            length += (size_t)snprintf(text + length, size - length, "%s%s", QuestPanel_GetStoneName(order[i]),
                                       i + 1 < CAIRN_STONES ? ", " : "\n");
        }
    }
    snprintf(text + length, size - length, "%s", GameText_Get(keys[hero->cain_quest], "Find Deckard Cain."));
}

void QuestPanel_Draw(QuestPanel *panel, const HeroSave *hero, int monsters_left, const int cairn_order[CAIRN_STONES]) {
    Sprite_DrawMulti(panel->background, 0, panel->x, panel->y, 2, 2);
    for (int i = 0; i < ACT_COUNT; i++) {
        // Each tab has an image in front and one in the background
        Sprite_DrawMulti(panel->tabs, (uint8_t)((i * 2) + (i == 0 ? 0 : 1)), panel->x + 2 + (i * TAB_WIDTH), panel->y,
                         1, 1);
    }
    for (int i = 0; i < QUEST_COUNT; i++) {
        const SDL_Rect socket = QuestPanel__GetSocket(panel, i);
        int            frame  = FRAME_LOCKED;
        if (i == 0 && hero->den_quest != DEN_QUEST_UNKNOWN) {
            frame = hero->den_quest == DEN_QUEST_REWARDED ? FRAME_DONE : FRAME_ACTIVE;
        }
        if (i == RAVEN_INDEX && hero->raven_quest != RAVEN_QUEST_UNKNOWN) {
            frame = hero->raven_quest == RAVEN_QUEST_REWARDED ? FRAME_DONE : FRAME_ACTIVE;
        }
        if (i == CAIN_INDEX && hero->cain_quest != CAIN_QUEST_UNKNOWN) {
            frame = hero->cain_quest == CAIN_QUEST_REWARDED ? FRAME_DONE : FRAME_ACTIVE;
        }
        Sprite_DrawMulti(panel->socket, panel->selected == i ? 1 : 0, socket.x, socket.y, 1, 1);
        Sprite_DrawMulti(panel->images[i], (uint8_t)frame, socket.x + IMAGE_OFFSET, socket.y + IMAGE_OFFSET, 1, 1);
    }

    char      key[16];
    char      text[256] = "This quest is not implemented yet.";
    TextLines lines;
    snprintf(key, sizeof(key), "qstsa1q%d", panel->selected + 1);
    Label_SetText(panel->title, GameText_Get(key, "Quest"));
    Label_Draw(panel->title, panel->x + (WIDTH / 2), panel->y + TITLE_Y);
    if (panel->selected == 0) {
        QuestPanel__DescribeDen(hero, monsters_left, text, sizeof(text));
    }
    if (panel->selected == RAVEN_INDEX) {
        QuestPanel__DescribeRaven(hero, text, sizeof(text));
    }
    if (panel->selected == CAIN_INDEX) {
        QuestPanel__DescribeCain(hero, cairn_order, text, sizeof(text));
    }
    TextLines_Split(&lines, text, TEXT_COLUMNS);
    for (int i = 0; i < lines.count && i < TEXT_ROWS; i++) {
        Label_SetText(panel->lines[i], lines.lines[i]);
        Label_Draw(panel->lines[i], panel->x + TEXT_X, panel->y + TEXT_Y + (i * ROW_HEIGHT));
    }
}
