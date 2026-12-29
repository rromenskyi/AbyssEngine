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

    // Blood Raven
    assert(!Conversation_GetRavenLine(PERSON_KASHYA, DEN_QUEST_CLEARED, RAVEN_QUEST_UNKNOWN, &line));
    assert(!Conversation_GetRavenLine(PERSON_AKARA, DEN_QUEST_REWARDED, RAVEN_QUEST_UNKNOWN, &line));
    assert(Conversation_GetRavenLine(PERSON_KASHYA, DEN_QUEST_REWARDED, RAVEN_QUEST_UNKNOWN, &line));
    check(line, "A1Q2InitKashya", "ESOUND_KASHYA_ACT1_Q2_INIT");
    assert(Conversation_GetRavenLine(PERSON_GHEED, DEN_QUEST_UNKNOWN, RAVEN_QUEST_KILLED, &line));
    check(line, "A1Q2SuccessfulGheed", "ESOUND_GHEED_ACT1_Q2_SUCCESS");
    assert(Conversation_AdvanceRaven(PERSON_KASHYA, RAVEN_QUEST_UNKNOWN) == RAVEN_QUEST_GIVEN);
    assert(Conversation_AdvanceRaven(PERSON_KASHYA, RAVEN_QUEST_GIVEN) == RAVEN_QUEST_GIVEN);
    assert(Conversation_AdvanceRaven(PERSON_GHEED, RAVEN_QUEST_KILLED) == RAVEN_QUEST_KILLED);
    assert(Conversation_AdvanceRaven(PERSON_KASHYA, RAVEN_QUEST_KILLED) == RAVEN_QUEST_REWARDED);
    assert(!Conversation_GetRavenLine(PERSON_KASHYA, DEN_QUEST_REWARDED, RAVEN_QUEST_REWARDED, &line));

    // The search for Cain
    assert(!Conversation_GetCainLine(PERSON_AKARA, DEN_QUEST_CLEARED, CAIN_QUEST_UNKNOWN, &line));
    assert(!Conversation_GetCainLine(PERSON_GHEED, DEN_QUEST_REWARDED, CAIN_QUEST_UNKNOWN, &line));
    assert(Conversation_GetCainLine(PERSON_AKARA, DEN_QUEST_REWARDED, CAIN_QUEST_UNKNOWN, &line));
    check(line, "A1Q4InitAkara", "ESOUND_AKARA_ACT1_Q4_INIT");
    assert(Conversation_GetCainLine(PERSON_CAIN, DEN_QUEST_REWARDED, CAIN_QUEST_RESCUED, &line));
    check(line, "A1Q4QuestSuccessfulCain", "ESOUND_CAIN_ACT1_Q4_SUCCESS");
    assert(Conversation_AdvanceCain(PERSON_AKARA, CAIN_QUEST_SCROLL) == CAIN_QUEST_KEY);
    assert(Conversation_AdvanceCain(PERSON_AKARA, CAIN_QUEST_KEY) == CAIN_QUEST_KEY);
    assert(Conversation_AdvanceCain(PERSON_KASHYA, CAIN_QUEST_SCROLL) == CAIN_QUEST_SCROLL);
    assert(!Conversation_GetCainLine(PERSON_AKARA, DEN_QUEST_REWARDED, CAIN_QUEST_REWARDED, &line));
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
