#undef NDEBUG
#include "../src/common/Conversation.h"
#include <assert.h>
#include <string.h>

static void check(SpokenLine line, const char *text, const char *sound) {
    assert(strcmp(line.text, text) == 0);
    assert(strcmp(line.sound, sound) == 0);
}

int main(void) {
    assert(Conversation_FindPerson("Akara") == PERSON_AKARA);
    assert(Conversation_FindPerson("Rogue") == NO_PERSON);
    assert(Conversation_FindPerson(NULL) == NO_PERSON);

    // Some classes are greeted in their own way
    check(Conversation_GetIntroduction(PERSON_AKARA, HERO_CLASS_DRUID), "AkaraIntroGossip1", "ESOUND_AKARA_ACT1_INTRO");
    check(Conversation_GetIntroduction(PERSON_WARRIV, HERO_CLASS_PALADIN), "WarrivAct1IntroPalGossip1",
          "ESOUND_WARRIV_ACT1_INTRO_PAL");
    check(Conversation_GetGossip(PERSON_GHEED, HERO_CLASS_NECROMANCER, 0), "GheedGossip1",
          "ESOUND_GHEED_ACT1_GOSSIP_NEC");
    check(Conversation_GetGossip(PERSON_GHEED, HERO_CLASS_NECROMANCER, 1), "GheedGossip3",
          "ESOUND_GHEED_ACT1_GOSSIP_2");
    check(Conversation_GetGossip(PERSON_GHEED, HERO_CLASS_DRUID, 4), "GheedGossip7", "ESOUND_GHEED_ACT1_GOSSIP_6");
    check(Conversation_GetGossip(PERSON_GHEED, HERO_CLASS_DRUID, 5), "GheedGossip3", "ESOUND_GHEED_ACT1_GOSSIP_2");

    // Only Akara gives the quest and the reward
    SpokenLine line;
    assert(!Conversation_GetDenLine(PERSON_KASHYA, DEN_QUEST_UNKNOWN, &line));
    assert(Conversation_AdvanceDen(PERSON_KASHYA, DEN_QUEST_CLEARED) == DEN_QUEST_CLEARED);
    assert(Conversation_GetDenLine(PERSON_AKARA, DEN_QUEST_UNKNOWN, &line));
    check(line, "A1Q1InitAkara", "ESOUND_AKARA_ACT1_Q1_INIT");
    assert(Conversation_AdvanceDen(PERSON_AKARA, DEN_QUEST_UNKNOWN) == DEN_QUEST_GIVEN);
    assert(Conversation_GetDenLine(PERSON_CHARSI, DEN_QUEST_GIVEN, &line));
    check(line, "A1Q1AfterInitCharsiMain", "ESOUND_CHARSI_ACT1_Q1_AFTER");
    assert(Conversation_AdvanceDen(PERSON_AKARA, DEN_QUEST_GIVEN) == DEN_QUEST_GIVEN);
    assert(Conversation_AdvanceDen(PERSON_AKARA, DEN_QUEST_ENTERED) == DEN_QUEST_ENTERED);
    assert(Conversation_AdvanceDen(PERSON_AKARA, DEN_QUEST_CLEARED) == DEN_QUEST_REWARDED);
    assert(!Conversation_GetDenLine(PERSON_AKARA, DEN_QUEST_REWARDED, &line));
    return 0;
}
