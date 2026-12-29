#undef NDEBUG
#include "../src/common/Conversation.h"
#include <assert.h>
#include <string.h>

static void check(SpokenLine line, const char *text, const char *sound) {
    assert(strcmp(line.text, text) == 0);
    assert(strcmp(line.sound, sound) == 0);
}

int main(void) {
    assert(Conversation_FindPerson("Akara", 1) == PERSON_AKARA);
    assert(Conversation_FindPerson("Rogue", 1) == NO_PERSON);
    assert(Conversation_FindPerson(NULL, 1) == NO_PERSON);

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

    SpokenLine line;

    // The search for Cain
    assert(!Conversation_GetCainLine(PERSON_AKARA, false, CAIN_QUEST_UNKNOWN, &line));
    assert(!Conversation_GetCainLine(PERSON_GHEED, true, CAIN_QUEST_UNKNOWN, &line));
    assert(Conversation_GetCainLine(PERSON_AKARA, true, CAIN_QUEST_UNKNOWN, &line));
    check(line, "A1Q4InitAkara", "ESOUND_AKARA_ACT1_Q4_INIT");
    assert(Conversation_GetCainLine(PERSON_CAIN, true, CAIN_QUEST_RESCUED, &line));
    check(line, "A1Q4QuestSuccessfulCain", "ESOUND_CAIN_ACT1_Q4_SUCCESS");
    assert(Conversation_AdvanceCain(PERSON_AKARA, CAIN_QUEST_SCROLL) == CAIN_QUEST_KEY);
    assert(Conversation_AdvanceCain(PERSON_AKARA, CAIN_QUEST_KEY) == CAIN_QUEST_KEY);
    assert(Conversation_AdvanceCain(PERSON_KASHYA, CAIN_QUEST_SCROLL) == CAIN_QUEST_SCROLL);
    assert(!Conversation_GetCainLine(PERSON_AKARA, true, CAIN_QUEST_REWARDED, &line));
    check(Conversation_GetGossip(PERSON_CAIN, HERO_CLASS_DRUID, 4), "CainGossip1", "ESOUND_CAIN_ACT1_GOSSIP_1");
    for (uint32_t seed = 0; seed < 100; seed++) {
        int      order[CAIRN_STONES];
        unsigned seen = 0;
        Conversation_GetCairnOrder(seed, order);
        for (int i = 0; i < CAIRN_STONES; i++) {
            seen |= 1U << order[i];
        }
        assert(seen == (1U << CAIRN_STONES) - 1);
    }
    return 0;
}
