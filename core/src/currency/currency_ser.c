#include "currency/currency_ser.h"
#include "api.h"
#include "currency.h"
#include "icon.h"
#include "metadata_ser.h"
#include "oplog.h"
#include "ser.h"
#include <sqlite3.h>
#include <stdint.h>
#include <stdlib.h>

_Static_assert(CURRENCY_CODE_MAX <= ENTITY_ID_MAX, "currency code must fit into EntityId");

#define CURRENCY_VERSION ((uint8_t)1)

static void currency_enc_w(FoncEncoder *enc, const Currency *c) {
    fonc_enc_u8(enc, CURRENCY_VERSION);
    fonc_enc_str(enc, c->code.s);
    fonc_enc_str(enc, c->icon.s);
    fonc_enc_u8(enc, c->minor_units);
    metadata_enc_w(enc, &c->metadata);
}

// при успішній сериалізації викликач має сам звільнити out
// паблік чисто для тестів
FoncResult currency_enc(const Currency *c, uint8_t **out, size_t *recorded) {
    *out = NULL;
    *recorded = 0;

    FoncEncoder size_counter = {.data = NULL};

    currency_enc_w(&size_counter, c);
    if (size_counter.overflow) {
        return FONC_ERR_INTERNAL_SER_COUNT_SIZE;
    }

    uint8_t *payload = calloc(1, size_counter.len);
    if (payload == NULL) {
        return FONC_ERR_NOMEM;
    }

    FoncEncoder enc = {.cap = size_counter.len, .data = payload};
    currency_enc_w(&enc, c);
    if (enc.overflow) {
        free(payload);
        return FONC_ERR_INTERNAL_ENCODE;
    }

    *recorded = enc.len;
    *out = payload;

    return FONC_OK;
}

// паблік чисто для тестів
// при помилці - вміст Currency *c - не визначений
FoncResult currency_dec(Currency *c, const uint8_t *payload, size_t size) {
    if (payload == NULL || size == 0) {
        return FONC_ERR_INTERNAL_DECODE_EMPTY_PAYLOAD;
    }

    FoncDecoder dec = {.data = payload, .len = size};

    uint8_t version = fonc_dec_u8(&dec);
    if (version != CURRENCY_VERSION) {
        return FONC_ERR_INTERNAL_SER_VERSION_DRIFT;
    }

    fonc_dec_str(&dec, c->code.s, CURRENCY_CODE_MAX + 1); // + \0
    fonc_dec_str(&dec, c->icon.s, ICON_MAX + 1);          // + \0
    c->minor_units = fonc_dec_u8(&dec);
    if (dec.error) {
        return FONC_ERR_INTERNAL_DECODE_TRUNCATED;
    }

    FoncResult rc = metadata_dec(&dec, &c->metadata);
    if (rc != FONC_OK) {
        return rc;
    }

    if (dec.pos < dec.len) {
        return FONC_ERR_INTERNAL_DECODE_TRAILING;
    }

    return FONC_OK;
}
