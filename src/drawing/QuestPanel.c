#include "QuestPanel.h"
#include "../common/GameText.h"
#include "../common/Logging.h"
#include "../common/Quests.h"
#include "../common/ResourcePaths.h"
#include "../common/TextLines.h"
#include "Label.h"
#include "Sprite.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH         320
#define PANEL_QUESTS  6
#define COLUMNS       3
#define ACT_COUNT     5
#define SHOWN_ACTS    5 // That have quests already
#define SHORT_ACT     4 // Only has three quests
#define SHORT_QUESTS  3
#define TAB_HEIGHT    30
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
#define FRAME_ACTIVE  0
#define FRAME_DONE    24
#define FRAME_LOCKED  26

struct QuestPanel {
    int     x;
    int     y;
    int     act; // That is shown, starts at 1
    int     selected;
    Sprite *background;
    Sprite *socket;
    Sprite *tabs;
    Sprite *images[SHOWN_ACTS * PANEL_QUESTS];
    Label  *title;
    Label  *lines[TEXT_ROWS];
};

static Sprite *QuestPanel__CreateSprite(const char *path, const char *palette_name) {
    Sprite *result = Sprite_Create(path, palette_name);
    Sprite_SetBlendMode(result, SDL_BLENDMODE_BLEND);
    return result;
}

static bool QuestPanel__HasQuest(int act, int quest) { return act != SHORT_ACT || quest < SHORT_QUESTS; }

QuestPanel *QuestPanel_Create(int x, int y, const char *palette_name) {
    QuestPanel *result = calloc(1, sizeof(QuestPanel));
    FAIL_IF_NULL(result);
    result->x          = x;
    result->y          = y;
    result->background = QuestPanel__CreateSprite(PANEL_QUEST_BACK, palette_name);
    result->socket     = QuestPanel__CreateSprite(PANEL_QUEST_SOCKET, palette_name);
    result->tabs       = QuestPanel__CreateSprite(PANEL_QUEST_TABS, palette_name);
    result->act        = 1;
    for (int i = 0; i < SHOWN_ACTS * PANEL_QUESTS; i++) {
        if (!QuestPanel__HasQuest((i / PANEL_QUESTS) + 1, i % PANEL_QUESTS)) {
            continue;
        }
        char path[64];
        snprintf(path, sizeof(path), PANEL_QUEST_IMAGE, (i / PANEL_QUESTS) + 1, (i % PANEL_QUESTS) + 1);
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
    for (int i = 0; i < SHOWN_ACTS * PANEL_QUESTS; i++) {
        if ((*panel)->images[i] != NULL) {
            Sprite_Destroy(&(*panel)->images[i]);
        }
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

void QuestPanel_ShowAct(QuestPanel *panel, int act) {
    panel->act      = SDL_clamp(act, 1, SHOWN_ACTS);
    panel->selected = QuestPanel__HasQuest(panel->act, panel->selected) ? panel->selected : 0;
}

void QuestPanel_Click(QuestPanel *panel, int x, int y) {
    const SDL_Point point = {x, y};
    const int       tab   = (x - panel->x - 2) / TAB_WIDTH;
    if (x >= panel->x + 2 && tab < SHOWN_ACTS && y >= panel->y && y < panel->y + TAB_HEIGHT) {
        panel->act      = tab + 1;
        panel->selected = QuestPanel__HasQuest(panel->act, panel->selected) ? panel->selected : 0;
    }
    for (int i = 0; i < PANEL_QUESTS; i++) {
        const SDL_Rect socket = QuestPanel__GetSocket(panel, i);
        if (SDL_PointInRect(&point, &socket) && QuestPanel__HasQuest(panel->act, i)) {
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

// Who gives the next quest, and which one comes before it
static void QuestPanel__DescribeStart(const HeroSave *hero, const QuestInfo *info, QuestId quest, char *text,
                                      size_t size) {
    if (!Quests_IsOffered(quest, hero->quests)) {
        char             key[16];
        const QuestInfo *required = Quests_GetInfo((QuestId)info->required);
        snprintf(key, sizeof(key), "qstsa%dq%d", required->act, required->number);
        snprintf(text, size, "First: %s", GameText_Get(key, "another quest"));
    } else if (info->giver != NO_PERSON) {
        snprintf(text, size, "Talk to %s.", Conversation_GetName(info->giver));
    } else {
        snprintf(text, size, "%s", GameText_Get("noactivequest", "Nobody knows about it yet."));
    }
}

static void QuestPanel__Describe(const HeroSave *hero, QuestId quest, int monsters_left, char *text, size_t size) {
    const QuestInfo *info  = Quests_GetInfo(quest);
    const int        stage = hero->quests[quest];
    char             left[64];
    if (stage == QUEST_STAGE_UNKNOWN) {
        QuestPanel__DescribeStart(hero, info, quest, text, size);
    } else if (stage == QUEST_STAGE_REWARDED || info->texts[stage] == NULL) {
        snprintf(text, size, "%s", GameText_Get("qstsComplete", "Quest completed."));
    } else {
        snprintf(text, size, "%s", GameText_Get(info->texts[stage], info->texts[stage]));
    }
    const size_t length = strlen(text);
    if (quest == QUEST_DEN && stage == QUEST_STAGE_ENTERED && monsters_left != UNKNOWN_MONSTER_COUNT) {
        QuestPanel_DescribeMonsters(monsters_left, left, sizeof(left));
        snprintf(text + length, size - length, "\n%s", left);
    }
    if (quest == QUEST_DEN && stage == QUEST_STAGE_REWARDED) {
        snprintf(text + length, size - length, "\n \nSkill points: %d. Press S to spend them.", hero->skill_points);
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
    const int stage = hero->quests[QUEST_CAIN];
    if (keys[stage] == NULL) {
        QuestPanel__DescribeStart(hero, Quests_GetInfo(QUEST_CAIN), QUEST_CAIN, text, size);
        return;
    }
    size_t length = 0;
    if (stage == CAIN_QUEST_KEY) {
        for (int i = 0; i < CAIRN_STONES; i++) {
            length += (size_t)snprintf(text + length, size - length, "%s%s", QuestPanel_GetStoneName(order[i]),
                                       i + 1 < CAIRN_STONES ? ", " : "\n");
        }
    }
    snprintf(text + length, size - length, "%s", GameText_Get(keys[stage], "Find Deckard Cain."));
}

void QuestPanel_Draw(QuestPanel *panel, const HeroSave *hero, int monsters_left, const int cairn_order[CAIRN_STONES]) {
    Sprite_DrawMulti(panel->background, 0, panel->x, panel->y, 2, 2);
    for (int i = 0; i < ACT_COUNT; i++) {
        // Each tab has an image in front and one in the background
        Sprite_DrawMulti(panel->tabs, (uint8_t)((i * 2) + (i + 1 == panel->act ? 0 : 1)),
                         panel->x + 2 + (i * TAB_WIDTH), panel->y, 1, 1);
    }
    for (int i = 0; i < PANEL_QUESTS && QuestPanel__HasQuest(panel->act, i); i++) {
        const SDL_Rect socket   = QuestPanel__GetSocket(panel, i);
        const int      quest    = Quests_Find(panel->act, i + 1);
        const int      stage    = quest == NO_QUEST ? 0 : hero->quests[quest];
        const bool     finished = quest != NO_QUEST && Quests_IsFinished((QuestId)quest, stage);
        const int      frame    = stage == 0 ? FRAME_LOCKED : (finished ? FRAME_DONE : FRAME_ACTIVE);
        Sprite_DrawMulti(panel->socket, panel->selected == i ? 1 : 0, socket.x, socket.y, 1, 1);
        Sprite_DrawMulti(panel->images[((panel->act - 1) * PANEL_QUESTS) + i], (uint8_t)frame, socket.x + IMAGE_OFFSET,
                         socket.y + IMAGE_OFFSET, 1, 1);
    }

    char      key[16];
    char      text[256] = "This quest is not implemented yet.";
    TextLines lines;
    snprintf(key, sizeof(key), "qstsa%dq%d", panel->act, panel->selected + 1);
    Label_SetText(panel->title, GameText_Get(key, "Quest"));
    Label_Draw(panel->title, panel->x + (WIDTH / 2), panel->y + TITLE_Y);
    const int quest = Quests_Find(panel->act, panel->selected + 1);
    if (quest == QUEST_CAIN) {
        QuestPanel__DescribeCain(hero, cairn_order, text, sizeof(text));
    } else if (quest != NO_QUEST && !Quests_HasStages((QuestId)quest)) {
        const int   stage = hero->quests[quest];
        const char *staff = quest == QUEST_STAFF    ? Quests_GetStaffText(stage)
                            : quest == QUEST_KHALIM ? Quests_GetKhalimText(stage)
                            : quest == QUEST_ICE    ? Quests_GetIceText((IceQuest)stage)
                                                    : Quests_GetBirdText((BirdQuest)stage);
        snprintf(text, sizeof(text), "%s",
                 staff == NULL ? GameText_Get("noactivequest", "Nobody knows about it yet.") : GameText_Get(staff, ""));
    } else if (quest != NO_QUEST) {
        QuestPanel__Describe(hero, (QuestId)quest, monsters_left, text, sizeof(text));
    }
    TextLines_Split(&lines, text, TEXT_COLUMNS);
    for (int i = 0; i < lines.count && i < TEXT_ROWS; i++) {
        Label_SetText(panel->lines[i], lines.lines[i]);
        Label_Draw(panel->lines[i], panel->x + TEXT_X, panel->y + TEXT_Y + (i * ROW_HEIGHT));
    }
}
