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

    // The second act
    check(stages, QUEST_RADAMENT, PERSON_ATMA, "A2Q1InitAtma", "ESOUND_ATMA_ACT2_Q1_INIT");
    assert(Quests_Enter(QUEST_RADAMENT, 49, stages) == QUEST_STAGE_UNKNOWN);
    stages[QUEST_RADAMENT] = Quests_Advance(QUEST_RADAMENT, PERSON_ATMA, stages);
    assert(stages[QUEST_RADAMENT] == QUEST_STAGE_GIVEN);
    assert(Quests_Enter(QUEST_RADAMENT, 48, stages) == QUEST_STAGE_GIVEN);
    assert(Quests_Enter(QUEST_RADAMENT, 49, stages) == QUEST_STAGE_ENTERED);

    // A place gives this one, and Drognan knows more
    assert(Quests_Enter(QUEST_SUN, 43, stages) == QUEST_STAGE_UNKNOWN);
    stages[QUEST_SUN] = Quests_Enter(QUEST_SUN, 44, stages);
    assert(stages[QUEST_SUN] == QUEST_STAGE_GIVEN);
    check(stages, QUEST_SUN, PERSON_DROGNAN, "A2Q3AfterInitDrognan", "ESOUND_DROGNAN_ACT2_Q3_AFTER");
    assert(Quests_Advance(QUEST_SUN, PERSON_ATMA, stages) == QUEST_STAGE_GIVEN);
    assert(Quests_Advance(QUEST_SUN, PERSON_DROGNAN, stages) == QUEST_STAGE_ENTERED);
    assert(!Quests_IsOffered(QUEST_ARCANE, stages));
    stages[QUEST_SUN] = QUEST_STAGE_DONE;
    assert(Quests_Advance(QUEST_SUN, PERSON_DROGNAN, stages) == QUEST_STAGE_REWARDED);
    stages[QUEST_ARCANE] = QUEST_STAGE_DONE;
    check(stages, QUEST_ARCANE, PERSON_GREIZ, "A2Q4SuccessfulGriez", "ESOUND_GREIZ_ACT2_Q4_SUCCESS");

    // The staff, in any order
    assert(!Quests_GetStaffLine(PERSON_CAIN_2, 0, &line) && Quests_GetStaffText(0) == NULL);
    assert(!Quests_GetStaffLine(PERSON_ATMA, STAFF_QUEST_SCROLL, &line));
    assert(Quests_GetStaffLine(PERSON_CAIN_2, STAFF_QUEST_SCROLL, &line));
    assert(strcmp(line.text, "A2Q2EarlyReturnScrollCain") == 0 &&
           strcmp(line.sound, "ESOUND_CAIN_ACT2_Q2_EARLY_SCROLL") == 0);
    const int read = Quests_AdvanceStaff(PERSON_CAIN_2, STAFF_QUEST_SCROLL | STAFF_QUEST_CUBE);
    assert(read == (STAFF_QUEST_SCROLL | STAFF_QUEST_CUBE | STAFF_QUEST_READ));
    assert(strcmp(Quests_GetStaffText(read), "qstsa2q22") == 0);
    assert(Quests_GetStaffLine(PERSON_CAIN_2, read | STAFF_QUEST_WHOLE, &line));
    assert(strcmp(line.text, "A2Q2SuccessfulStaffCain") == 0);
    assert(!Quests_IsFinished(QUEST_STAFF, read) && Quests_IsFinished(QUEST_STAFF, STAFF_QUEST_PLACED));
    int tombs[7] = {0};
    for (uint32_t seed = 0; seed < 700; seed++) {
        const int tomb = Quests_GetTrueTomb(seed);
        assert(tomb >= 66 && tomb <= 72);
        tombs[tomb - 66]++;
    }
    for (int i = 0; i < 7; i++) {
        assert(tombs[i] > 50);
    }

    for (int i = 0; i < QUEST_COUNT; i++) {
        const QuestInfo *info = Quests_GetInfo((QuestId)i);
        assert(info->number >= 1 && info->number <= QUESTS_PER_ACT && Quests_Find(info->act, info->number) == i);
        assert(info->required != i && info->required < QUEST_COUNT);
    }
    assert(Quests_Find(1, 7) == NO_QUEST && Quests_Find(9, 1) == NO_QUEST);

    // The third act
    check(stages, QUEST_TOME, PERSON_ALKOR, "A3Q1InitAlkor", "ESOUND_ALKOR_ACT3_Q1_INIT");
    stages[QUEST_TOME] = QUEST_STAGE_DONE;
    check(stages, QUEST_TOME, PERSON_CAIN_3, "A3Q1SuccessfulCainAct3", "ESOUND_CAIN_ACT3_Q1_SUCCESS");
    check(stages, QUEST_TOME, PERSON_MESHIF_3, "A3Q1SuccessfulMeshifAct3", "ESOUND_MESHIF_ACT3_Q1_SUCCESS");
    assert(Quests_Advance(QUEST_TOME, PERSON_ALKOR, stages) == QUEST_STAGE_REWARDED);
    assert(!Quests_IsOffered(QUEST_GUARDIAN, stages));

    assert(Quests_GetKhalimLine(PERSON_CAIN_3, 0, &line) && strcmp(line.text, "A3Q2InitCain") == 0);
    int parts = Quests_AdvanceKhalim(PERSON_CAIN_3, KHALIM_QUEST_EYE);
    assert(parts == (KHALIM_QUEST_EYE | KHALIM_QUEST_TOLD) && Quests_AdvanceKhalim(PERSON_ORMUS, 0) == 0);
    assert(Quests_GetKhalimLine(PERSON_CAIN_3, parts, &line) && strcmp(line.sound, "ESOUND_CAIN_ACT3_Q2_EARLYEYE") == 0);
    assert(strcmp(Quests_GetKhalimText(parts), "qstsa3q22") == 0 && Quests_GetKhalimText(0) == NULL);
    parts |= KHALIM_QUEST_WHOLE;
    assert(Quests_GetKhalimLine(PERSON_CAIN_3, parts, &line) && strcmp(line.text, "A3Q2SuccessfulCain") == 0);
    assert(!Quests_IsFinished(QUEST_KHALIM, parts) && Quests_IsFinished(QUEST_KHALIM, parts | KHALIM_QUEST_SMASHED));
    assert(!Quests_GetLine(QUEST_KHALIM, PERSON_CAIN_3, stages, &line) && !Quests_HasStages(QUEST_BIRD));

    // Somebody has an answer at each stage of the Golden Bird, and the next stage comes after that
    const Person holders[] = {PERSON_CAIN_3, PERSON_MESHIF_3, PERSON_CAIN_3, PERSON_ALKOR, PERSON_ALKOR};
    BirdQuest    bird      = BIRD_QUEST_FIGURINE;
    assert(!Conversation_GetBirdLine(PERSON_CAIN_3, BIRD_QUEST_UNKNOWN, &line));
    for (int i = 0; i < 5; i++) {
        assert(Quests_GetBirdText(bird) != NULL && Conversation_GetBirdLine(holders[i], bird, &line));
        assert(Conversation_AdvanceBird(PERSON_NATALYA, bird) == bird);
        bird = Conversation_AdvanceBird(holders[i], bird);
    }
    assert(bird == BIRD_QUEST_REWARDED && Quests_IsFinished(QUEST_BIRD, bird));

    // The fourth act has fewer texts
    check(stages, QUEST_IZUAL, PERSON_TYRAEL, "A4Q1InitTyrael", "ESOUND_TYRAEL_ACT4_Q1_INIT");
    stages[QUEST_GUARDIAN] = QUEST_STAGE_ENTERED;
    check(stages, QUEST_FORGE, PERSON_CAIN_4, "A4Q3InitNoStoneCain", "ESOUND_CAIN_ACT4_Q3_INIT_NO_STONE");
    stages[QUEST_GUARDIAN] = QUEST_STAGE_DONE;
    check(stages, QUEST_FORGE, PERSON_CAIN_4, "A4Q3InitHasStoneCain", "ESOUND_CAIN_ACT4_Q3_INIT_HAS_STONE");
    stages[QUEST_FORGE] = QUEST_STAGE_GIVEN;
    assert(!Quests_GetLine(QUEST_FORGE, PERSON_CAIN_4, stages, &line));
    stages[QUEST_DIABLO] = QUEST_STAGE_ENTERED;
    check(stages, QUEST_DIABLO, PERSON_CAIN_4, "A4Q2AfterInitCain", "ESOUND_CAIN_ACT4_Q2_AFTER");
    stages[QUEST_DIABLO] = QUEST_STAGE_DONE;
    check(stages, QUEST_DIABLO, PERSON_TYRAEL, "A4Q2ExpansionSuccessTyrael", "ESOUND_TYRAEL_ACT4_Q2_SUCCESSEXP");
    assert(!Quests_GetLine(QUEST_IZUAL, PERSON_HALBU, stages, &line) && Conversation_IsSilent(PERSON_JAMELLA));

    // Anya below the ice
    assert(!Conversation_GetIceLine(PERSON_MALAH, false, ICE_QUEST_UNKNOWN, &line));
    assert(Conversation_GetIceLine(PERSON_MALAH, true, ICE_QUEST_UNKNOWN, &line));
    assert(strcmp(line.text, "A5Q3InitMalah") == 0);
    assert(Conversation_GetIceLine(PERSON_CAIN_5, true, ICE_QUEST_FOUND, &line));
    assert(strcmp(line.sound, "ESOUND_CAIN_ACT5_Q3_FOUND") == 0);
    assert(Conversation_AdvanceIce(PERSON_LARZUK, true, ICE_QUEST_UNKNOWN) == ICE_QUEST_UNKNOWN);
    assert(Conversation_AdvanceIce(PERSON_MALAH, true, ICE_QUEST_UNKNOWN) == ICE_QUEST_GIVEN);
    assert(Conversation_AdvanceIce(PERSON_MALAH, true, ICE_QUEST_GIVEN) == ICE_QUEST_GIVEN);
    assert(Conversation_AdvanceIce(PERSON_MALAH, true, ICE_QUEST_FOUND) == ICE_QUEST_POTION);
    assert(Conversation_AdvanceIce(PERSON_ANYA, true, ICE_QUEST_FREE) == ICE_QUEST_FREE);
    assert(Conversation_AdvanceIce(PERSON_MALAH, true, ICE_QUEST_FREE) == ICE_QUEST_THANKED);
    assert(Conversation_AdvanceIce(PERSON_ANYA, true, ICE_QUEST_THANKED) == ICE_QUEST_REWARDED);
    assert(Quests_IsFinished(QUEST_ICE, ICE_QUEST_REWARDED) && !Quests_IsFinished(QUEST_ICE, ICE_QUEST_THANKED));
    return 0;
}
