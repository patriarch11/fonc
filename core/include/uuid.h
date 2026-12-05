/**
 * публічний заголовок uuid, його тянемо в currency, account і другі публічні заголовки
 * в публічних загаловках не має бути нічого шо розкриває внутрянку двіжка, шою не тянуть все апі
 * вендорів туди і тд
 */
#ifndef FONC_UUID_H
#define FONC_UUID_H

#include <stdint.h>

#define UUID_SIZE 16
#define UUID_STRING_SIZE 37 // 32 цифри шістнадцятиричні + 4 дефіси + \0

typedef struct {
    uint8_t bytes[UUID_SIZE];
} Uuid;

void uuid_to_string(Uuid id, char out[UUID_STRING_SIZE]);

#endif
