#ifndef FONC_METADATA_INTERNAL_H
#define FONC_METADATA_INTERNAL_H

#include "api.h"
#include "metadata.h"
#include "ser.h"
#include "ser_macro.h" // IWYU pragma: keep
#include "uuid.h"

#define METADATA_VERSION ((uint8_t)1)

// x-макрос тут чисто для прикладу шо так робить можна
#define METADATA_FIELDS(ctx, obj, X)                                                               \
    X(ctx, obj, BOOL, has_created_by, 1)                                                           \
    X(ctx, obj, UUID, created_by, UUID_SIZE)                                                       \
    X(ctx, obj, I64, created_at, 8)                                                                \
    X(ctx, obj, U64, hlc, 8)                                                                       \
    X(ctx, obj, BOOL, deleted, 1)

/**
 * для сінк протокола джерело правди одне - oplog
 * те шо тут сериалізуємо hlc і deleted - це просто стан знімку
 * а не інфа для сінка.
 */

// оверфлоу буфера енкодера буде перевіряти той, кому належить метадата
static inline void metadata_enc(FoncEncoder *enc, const Metadata *m) {
    fonc_enc_u8(enc, METADATA_VERSION);
    METADATA_FIELDS(enc, m, X_ENC);
}

static inline FoncResult metadata_dec(FoncDecoder *dec, Metadata *m) {
    uint8_t version = fonc_dec_u8(dec);
    if (dec->error) {
        return FONC_ERR_INTERNAL_DECODE;
    }
    if (version != METADATA_VERSION) {
        return FONC_ERR_INTERNAL_SER_VERSION_DRIFT;
    }

    METADATA_FIELDS(dec, m, X_DEC);

    return dec->error ? FONC_ERR_INTERNAL_DECODE : FONC_OK;
}

#endif
