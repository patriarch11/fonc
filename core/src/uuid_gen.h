#ifndef FONC_UUID_GEN_H
#define FONC_UUID_GEN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "uuid.h"

typedef struct {
    Uuid last;
    bool has_last;
} UuidGen;

typedef enum {
    UUID_OK = 0,
    UUID_ERR_TIMESTAMP,
    UUID_ERR_PARSE,
} UuidError;

UuidError uuid_generate(UuidGen *gen, uint64_t now_ms, const uint8_t rnd[10], Uuid *out);

UuidError uuid_from_string(const char *str, size_t len, Uuid *out);

bool uuid_eq(Uuid a, Uuid b);

int uuid_cmp(Uuid a, Uuid b);

uint64_t uuid_timestamp_ms(Uuid id);

#endif
