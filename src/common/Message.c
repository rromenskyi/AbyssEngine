#include "Message.h"
#include <math.h>
#include <string.h>

#define POSITION_UNIT 256.0

static void Message__Write(Message *message, uint32_t value, size_t size) {
    if (message->size + size > sizeof(message->data)) {
        message->broken = true;
        return;
    }
    for (size_t i = 0; i < size; i++) {
        message->data[message->size++] = (uint8_t)(value >> (i * 8));
    }
}

static uint32_t Message__Read(Message *message, size_t size) {
    uint32_t result = 0;
    if (message->broken || message->position + size > message->size) {
        message->broken = true;
        return 0;
    }
    for (size_t i = 0; i < size; i++) {
        result |= (uint32_t)message->data[message->position++] << (i * 8);
    }
    return result;
}

void Message_WriteU8(Message *message, uint32_t value) { Message__Write(message, value, 1); }

void Message_WriteU16(Message *message, uint32_t value) { Message__Write(message, value, 2); }

void Message_WriteU32(Message *message, uint32_t value) { Message__Write(message, value, 4); }

void Message_WritePosition(Message *message, double value) {
    const double units = floor(value * POSITION_UNIT);
    Message_WriteU32(message, units > 0 && units < 4294967295.0 ? (uint32_t)units : 0); // Maps begin at zero
}

void Message_WriteText(Message *message, const char *text) {
    const size_t length = strlen(text);
    if (length > UINT8_MAX || message->size + 1 + length > sizeof(message->data)) {
        message->broken = true;
        return;
    }
    Message_WriteU8(message, (uint32_t)length);
    memcpy(&message->data[message->size], text, length);
    message->size += length;
}

uint8_t Message_ReadU8(Message *message) { return (uint8_t)Message__Read(message, 1); }

uint16_t Message_ReadU16(Message *message) { return (uint16_t)Message__Read(message, 2); }

uint32_t Message_ReadU32(Message *message) { return Message__Read(message, 4); }

double Message_ReadPosition(Message *message) { return Message_ReadU32(message) / POSITION_UNIT; }

void Message_ReadText(Message *message, char *text, size_t size) {
    const size_t length = Message_ReadU8(message);
    text[0]             = '\0';
    if (message->broken || length >= size || message->position + length > message->size) {
        message->broken = true;
        return;
    }
    memcpy(text, &message->data[message->position], length);
    text[length]       = '\0';
    message->position += length;
}

bool Message_IsComplete(const Message *message) { return !message->broken && message->position == message->size; }
