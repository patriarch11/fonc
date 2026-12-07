#ifndef FONC_METADATA_INTERNAL_H
#define FONC_METADATA_INTERNAL_H

#include "api.h"
#include "metadata.h"
#include "ser.h"

#define METADATA_VERSION ((uint8_t)1)

/**
 * для сінк протокола джерело правди одне - oplog
 * те шо тут сериалізуємо hlc і deleted - це просто стан знімку
 * а не інфа для сінка.
 */

// оверфлоу буфера енкодера буде перевіряти той, кому належить метадата
static inline void metadata_enc_w(FoncEncoder *enc, const Metadata *m) {
    fonc_enc_u8(enc, METADATA_VERSION);
    fonc_enc_bool(enc, m->has_created_by);
    fonc_enc_uuid(enc, m->created_by);
    fonc_enc_i64(enc, m->created_at);
    fonc_enc_u64(enc, m->hlc);
    fonc_enc_bool(enc, m->deleted);
}

static inline FoncResult metadata_dec(FoncDecoder *dec, Metadata *m) {
    uint8_t version = fonc_dec_u8(dec);
    if (dec->error) {
        return FONC_ERR_INTERNAL_DECODE;
    }
    if (version != METADATA_VERSION) {
        return FONC_ERR_INTERNAL_SER_VERSION_DRIFT;
    }

    m->has_created_by = fonc_dec_bool(dec);
    m->created_by = fonc_dec_uuid(dec);
    m->created_at = fonc_dec_i64(dec);
    m->hlc = fonc_dec_u64(dec);
    m->deleted = fonc_dec_bool(dec);

    return dec->error ? FONC_ERR_INTERNAL_DECODE : FONC_OK;
}

#endif
