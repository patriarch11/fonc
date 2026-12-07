#ifndef FONC_SYNC_H
#define FONC_SYNC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "uuid.h"

#define U64_SIZE sizeof(uint64_t)  // 8
#define U8_SIZE sizeof(uint8_t)    // 1
#define SIZE_T_SIZE sizeof(size_t) // 8 бо у нас під 64 бітну ios і macos

typedef struct {
    uint8_t *data; // якщо стоїть NULL,  то ендкодер просто буде рахувать розмір
    size_t len;
    const size_t cap;
    bool overflow;
} FoncEncoder;

// little endian
void fonc_enc_u64(FoncEncoder *enc, uint64_t v);
void fonc_enc_i64(FoncEncoder *enc, int64_t v);
void fonc_enc_size_t(FoncEncoder *enc, size_t v);

void fonc_enc_u8(FoncEncoder *enc, uint8_t v);
void fonc_enc_bool(FoncEncoder *enc, bool v);
void fonc_enc_uuid(FoncEncoder *enc, Uuid v);
void fonc_enc_raw(FoncEncoder *enc, const void *v, size_t n);
// size_t,...value
void fonc_enc_str(FoncEncoder *enc, const char *v);

typedef struct {
    const uint8_t *data;
    const size_t len;
    size_t pos;
    bool error;
} FoncDecoder;

// little endian
uint64_t fonc_dec_u64(FoncDecoder *dec);
int64_t fonc_dec_i64(FoncDecoder *dec);
size_t fonc_dec_size_t(FoncDecoder *dec);

uint8_t fonc_dec_u8(FoncDecoder *dec);
bool fonc_dec_bool(FoncDecoder *dec);
Uuid fonc_dec_uuid(FoncDecoder *dec);
void fonc_dec_raw(FoncDecoder *dec, void *out, size_t n);
void fonc_dec_str(FoncDecoder *dec, char *out, size_t out_size);

#endif
