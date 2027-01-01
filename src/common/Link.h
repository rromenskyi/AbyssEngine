#ifndef ABYSS_LINK_H
#define ABYSS_LINK_H

#include <stddef.h>

// A connection that delivers all bytes in order, or breaks. The functions return the number of bytes, zero if nothing
// is possible now, or a negative number if it is broken.
typedef struct Link {
    void *context;
    int (*send)(void *context, const void *data, size_t size);
    int (*receive)(void *context, void *data, size_t size);
    void (*close)(void *context); // Also frees the context
} Link;

#endif // ABYSS_LINK_H
