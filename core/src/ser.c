#include "ser.h"
#include "uuid.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/********************************* encoder *********************************/
// // TODO: додать режим канутера, шоб руками розмір структур не рахувать
// // зробить як в sprintf

static bool fonc_enc_has(FoncEncoder *dec, size_t n) {
    if (dec->overflow || dec->cap - dec->len < n) {
        dec->overflow = true;
        return false;
    }

    return true;
}

void fonc_enc_u64(FoncEncoder *enc, uint64_t v) {
    if (!fonc_enc_has(enc, U64_SIZE)) return;
    for (size_t i = 0; i < U64_SIZE; i++) {
        enc->data[enc->len++] = (uint8_t)(v >> (8 * i));
    }
}

void fonc_enc_i64(FoncEncoder *enc, int64_t v) {
    fonc_enc_u64(enc, (uint64_t)v);
}

void fonc_enc_size_t(FoncEncoder *enc, size_t v) {
    fonc_enc_u64(enc, (uint64_t)v);
}

void fonc_enc_u8(FoncEncoder *enc, uint8_t v) {
    if (!fonc_enc_has(enc, U8_SIZE)) return;
    enc->data[enc->len++] = v;
}

void fonc_enc_bool(FoncEncoder *enc, bool v) {
    fonc_enc_u8(enc, (uint8_t)v);
}

void fonc_enc_uuid(FoncEncoder *enc, Uuid v) {
    if (!fonc_enc_has(enc, UUID_SIZE)) return;
    memcpy(enc->data + enc->len, v.bytes, UUID_SIZE);
    enc->len += UUID_SIZE;
}

void fonc_enc_raw(FoncEncoder *enc, void *v, size_t n) {
    if (!fonc_enc_has(enc, n)) return;
    memcpy(enc->data + enc->len, v, n);
    enc->len += n;
}

// size_t,...value
void fonc_enc_str(FoncEncoder *enc, const char *v) {
    size_t n = strlen(v);
    if (!fonc_enc_has(enc, n + SIZE_T_SIZE)) return;

    // записали size
    fonc_enc_size_t(enc, n);
    // записали дані
    fonc_enc_raw(enc, (void *)v, n);
}

/********************************* decoder *********************************/

static bool fonc_dec_has(FoncDecoder *dec, size_t n) {
    if (dec->error || dec->len - dec->pos < n) {
        dec->error = true;
        return false;
    }
    return true;
}

// little endian
uint64_t fonc_dec_u64(FoncDecoder *dec) {
    uint64_t res = 0;
    if (!fonc_dec_has(dec, U64_SIZE)) return res;

    for (size_t i = 0; i < U64_SIZE; i++) {
        res = res | ((uint64_t)dec->data[dec->pos++] << 8 * i);
    }

    return res;
}

int64_t fonc_dec_i64(FoncDecoder *dec) {
    return (int64_t)(fonc_dec_u64(dec));
}

size_t fonc_dec_size_t(FoncDecoder *dec) {
    return (size_t)(fonc_dec_u64(dec));
}

uint8_t fonc_dec_u8(FoncDecoder *dec) {
    if (!fonc_dec_has(dec, U8_SIZE)) return 0;
    return dec->data[dec->pos++];
}

bool fonc_dec_bool(FoncDecoder *dec) {
    return (bool)fonc_dec_u8(dec);
}

Uuid fonc_dec_uuid(FoncDecoder *dec) {
    if (!fonc_dec_has(dec, UUID_SIZE)) return (Uuid){0};
    Uuid res;

    memcpy(&res, dec->data + dec->pos, UUID_SIZE);
    dec->pos += UUID_SIZE;

    return res;
}

void fonc_dec_raw(FoncDecoder *dec, void *out, size_t n) {
    if (!fonc_dec_has(dec, n)) return;

    memcpy(out, dec->data + dec->pos, n);
    dec->pos += n;
}

void fonc_dec_str(FoncDecoder *dec, char *out, size_t out_size) {
    size_t n = fonc_dec_size_t(dec);
    if (n == 0) {
        out[0] = '\0';
        return;
    }
    // n == out_size не проходить вже
    // бо в енкодері беремо довжину з strlen, він не рахує \0, його тут дописуємо
    if (n >= out_size) {
        dec->error = true;
        return;
    }

    fonc_dec_raw(dec, out, n);
    out[n] = '\0';
}
