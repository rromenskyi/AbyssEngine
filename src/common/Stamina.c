#include "Stamina.h"

// All of these are our own choice
#define DRAIN_SCALE 0.12 // Points per second for each point of the drain
#define WALK_GAIN   0.03 // Parts of everything per second
#define REST_GAIN   0.08
#define AWAKE       0.15 // The part from which on somebody can run again
#define POTION_TIME 30   // Seconds

void Stamina_Fill(Stamina *stamina, double max) { *stamina = (Stamina){.amount = max}; }

void Stamina_Drink(Stamina *stamina, double max) { *stamina = (Stamina){.amount = max, .fresh = POTION_TIME}; }

void Stamina_Update(Stamina *stamina, double max, int drain, StaminaUse use, double seconds) {
    if (use != STAMINA_USE_RUN) {
        stamina->amount += max * (use == STAMINA_USE_WALK ? WALK_GAIN : REST_GAIN) * seconds;
    } else if (seconds > stamina->fresh) {
        stamina->amount -= drain * DRAIN_SCALE * (seconds - stamina->fresh);
    }
    stamina->fresh = stamina->fresh > seconds ? stamina->fresh - seconds : 0;
    if (stamina->amount <= 0) {
        stamina->amount = 0;
        stamina->tired  = true;
    }
    if (stamina->amount >= max * AWAKE) {
        stamina->tired = false;
    }
    stamina->amount = stamina->amount > max ? max : stamina->amount;
}
