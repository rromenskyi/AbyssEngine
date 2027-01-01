#ifndef ABYSS_RANDOM_H
#define ABYSS_RANDOM_H

#include <stdbool.h>
#include <stddef.h>

// Bytes of the operating system that nobody can guess, for keys. Nothing for the rules of the game, those need the same
// numbers on all computers. Returns false if there are none.
bool Random_Fill(void *data, size_t size);

#endif // ABYSS_RANDOM_H
