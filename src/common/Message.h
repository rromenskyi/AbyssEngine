#ifndef ABYSS_MESSAGE_H
#define ABYSS_MESSAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MESSAGE_MAX_SIZE 4096

// Bytes for another computer. Every number has a fixed size and order, so it does not matter what kind of computer it
// is. Writing too much or reading more than there is sets the flag, and gives zeros.
typedef struct Message {
    uint8_t data[MESSAGE_MAX_SIZE];
    size_t  size;
    size_t  position; // Of the reader
    bool    broken;
} Message;

void Message_WriteU8(Message *message, uint32_t value);
void Message_WriteU16(Message *message, uint32_t value);
void Message_WriteU32(Message *message, uint32_t value);
void Message_WritePosition(Message *message, double value); // In subtiles
void Message_WriteText(Message *message, const char *text); // Up to 255 bytes

uint8_t  Message_ReadU8(Message *message);
uint16_t Message_ReadU16(Message *message);
uint32_t Message_ReadU32(Message *message);
double   Message_ReadPosition(Message *message);
void     Message_ReadText(Message *message, char *text, size_t size); // Too long ones are broken

bool Message_IsComplete(const Message *message); // Everything was read, and there was nothing else

#endif // ABYSS_MESSAGE_H
