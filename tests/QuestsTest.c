#undef NDEBUG
#include "../src/common/Quests.h"
#include <assert.h>
#include <string.h>

static void check(const int *stages, QuestId quest, Person person, const char *text, const char *sound) {
    SpokenLine line;
    assert(Quests_GetLine(quest, person, stages, &line));
    assert(strcmp(line.text, text) == 0 && strcmp(line.sound, sound) == 0);
}

int main(void) {
    int        stages[QUEST_COUNT] = {0};
    SpokenLine line;

    // Only Akara gives the first quest and its reward
    assert(!Quests_GetLine(QUEST_DEN, PERSON_KASHYA, stages, &line));
    check(stages, QUEST_DEN, PERSON_AKARA, "A1Q1InitAkara", "ESOUND_AKARA_ACT1_Q1_INIT");
    assert(Quests_Advance(QUEST_DEN, PERSON_KASHYA, stages) == QUEST_STAGE_UNKNOWN);
    stages[QUEST_DEN] = Quests_Advance(QUEST_DEN, PERSON_AKARA, stages);
    assert(stages[QUEST_DEN] == QUEST_STAGE_GIVEN);
    check(stages, QUEST_DEN, PERSON_CHARSI, "A1Q1AfterInitCharsiMain", "ESOUND_CHARSI_ACT1_Q1_AFTER");
    assert(Quests_Advance(QUEST_DEN, PERSON_AKARA, stages) == QUEST_STAGE_GIVEN);
    assert(!Quests_GetLine(QUEST_DEN, PERSON_CAIN, stages, &line) &&
           !Quests_GetLine(QUEST_DEN, PERSON_FARA, stages, &line));

    // The next ones wait for it
    assert(!Quests_IsOffered(QUEST_RAVEN, stages) && !Quests_GetLine(QUEST_RAVEN, PERSON_KASHYA, stages, &line));
    stages[QUEST_DEN] = QUEST_STAGE_DONE;
    assert(!Quests_IsOffered(QUEST_RAVEN, stages));
    assert(Quests_Advance(QUEST_DEN, PERSON_KASHYA, stages) == QUEST_STAGE_DONE);
    stages[QUEST_DEN] = Quests_Advance(QUEST_DEN, PERSON_AKARA, stages);
    assert(stages[QUEST_DEN] == QUEST_STAGE_REWARDED && !Quests_GetLine(QUEST_DEN, PERSON_AKARA, stages, &line));
    assert(Quests_IsOffered(QUEST_RAVEN, stages) && Quests_IsOffered(QUEST_CAIN, stages));
    check(stages, QUEST_RAVEN, PERSON_KASHYA, "A1Q2InitKashya", "ESOUND_KASHYA_ACT1_Q2_INIT");
    stages[QUEST_RAVEN] = QUEST_STAGE_DONE;
    check(stages, QUEST_RAVEN, PERSON_GHEED, "A1Q2SuccessfulGheed", "ESOUND_GHEED_ACT1_Q2_SUCCESS");

    // The last quest of the act waits for the whole search for Cain
    stages[QUEST_CAIN] = CAIN_QUEST_OPENED;
    assert(!Quests_IsOffered(QUEST_ANDARIEL, stages));
    stages[QUEST_CAIN] = CAIN_QUEST_REWARDED;
    check(stages, QUEST_ANDARIEL, PERSON_CAIN, "A1Q6InitCain", "ESOUND_CAIN_ACT1_Q6_INIT");
    stages[QUEST_ANDARIEL] = QUEST_STAGE_DONE;
    assert(Quests_Advance(QUEST_ANDARIEL, PERSON_CAIN, stages) == QUEST_STAGE_DONE);
    assert(Quests_Advance(QUEST_ANDARIEL, PERSON_WARRIV, stages) == QUEST_STAGE_REWARDED);

    assert(Quests_IsFinished(QUEST_TOWER, QUEST_STAGE_DONE) && !Quests_IsFinished(QUEST_TOWER, QUEST_STAGE_ENTERED));
    assert(!Quests_IsFinished(QUEST_DEN, QUEST_STAGE_DONE) && Quests_IsFinished(QUEST_DEN, QUEST_STAGE_REWARDED));
    assert(!Quests_IsFinished(QUEST_CAIN, CAIN_QUEST_OPENED) && Quests_IsFinished(QUEST_CAIN, CAIN_QUEST_REWARDED));

    // Nobody gives this one, and nobody has to reward it
    assert(!Quests_GetLine(QUEST_TOWER, PERSON_AKARA, stages, &line));
    assert(Quests_Advance(QUEST_TOWER, NO_PERSON, stages) == QUEST_STAGE_UNKNOWN);

    for (int i = 0; i < QUEST_COUNT; i++) {
        const QuestInfo *info = Quests_GetInfo((QuestId)i);
        assert(info->number >= 1 && info->number <= QUESTS_PER_ACT && Quests_Find(info->act, info->number) == i);
        assert(info->required != i && info->required < QUEST_COUNT);
    }
    assert(Quests_Find(1, 7) == NO_QUEST && Quests_Find(9, 1) == NO_QUEST);
    return 0;
}
