#ifndef ABYSS_STAMINA_H
#define ABYSS_STAMINA_H

#include <stdbool.h>

typedef enum StaminaUse { STAMINA_USE_REST, STAMINA_USE_WALK, STAMINA_USE_RUN } StaminaUse;

// How long somebody can still run
typedef struct Stamina {
    double amount;
    double fresh; // Seconds in which running costs nothing, after a potion
    bool   tired; // Has to walk until some of it is back
} Stamina;

void Stamina_Fill(Stamina *stamina, double max);  // After a rest
void Stamina_Drink(Stamina *stamina, double max); // A potion

// The drain is the number in the table of classes
void Stamina_Update(Stamina *stamina, double max, int drain, StaminaUse use, double seconds);

#endif // ABYSS_STAMINA_H
