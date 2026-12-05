#include "uuid.h"

#include <string.h>
#include <uuidv7.h>

UuidError uuid_generate(UuidGen *gen, uint64_t now_ms, const uint8_t rnd[10], Uuid *out) {
    Uuid id;
    int8_t status = uuidv7_generate(id.bytes, now_ms, rnd,
                                    gen->has_last ? gen->last.bytes : NULL);
    if (status < 0) {
        return UUID_ERR_TIMESTAMP;
    }

    gen->last = id;
    gen->has_last = true;
    *out = id;
    return UUID_OK;
}

void uuid_to_string(Uuid id, char out[UUID_STRING_SIZE]) {
    uuidv7_to_string(id.bytes, out);
}

UuidError uuid_from_string(const char *str, size_t len, Uuid *out) {
    if (len != UUID_STRING_SIZE - 1) {
        return UUID_ERR_PARSE;
    }

    char buf[UUID_STRING_SIZE];
    memcpy(buf, str, len);
    buf[len] = '\0';

    Uuid id;
    if (uuidv7_from_string(buf, id.bytes) != 0) {
        return UUID_ERR_PARSE;
    }
    *out = id;
    return UUID_OK;
}

bool uuid_eq(Uuid a, Uuid b) {
    return memcmp(a.bytes, b.bytes, sizeof a.bytes) == 0;
}

int uuid_cmp(Uuid a, Uuid b) {
    return memcmp(a.bytes, b.bytes, sizeof a.bytes);
}

uint64_t uuid_timestamp_ms(Uuid id) {
    uint64_t ms = 0;
    for (int i = 0; i < 6; i++) {
        ms = (ms << 8) | id.bytes[i];
    }
    return ms;
}
