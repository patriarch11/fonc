#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "currency.h"
#include "currency/currency_ser.h"
#include "metadata_ser.h"
#include "ser.h"
#include "tests.h"

// метадата завжди останнім блоком, 35 байтів (див. test_metadata.c)
#define METADATA_ENCODED_SIZE 35

// version 1 + code (8 + 3) + icon (8 + 7) + minor_units 1 + metadata 35
#define TEST_CURRENCY_ENCODED_SIZE 63

static Currency make_test_currency(void) {
    Currency c = {
        .code = {.s = "UAH"},
        .icon = {.s = "hryvnia"},
        .minor_units = 2,
        .metadata =
            {
                .has_created_by = true,
                .created_at = (int64_t)TEST_NOW_MS,
                .hlc = ((uint64_t)TEST_NOW_MS << 16) | 3,
                .deleted = true,
            },
    };
    for (size_t i = 0; i < UUID_SIZE; i++) {
        c.metadata.created_by.bytes[i] = (uint8_t)(0xB0 + i);
    }
    return c;
}

static bool currency_eq(const Currency *a, const Currency *b) {
    const Metadata *ma = &a->metadata, *mb = &b->metadata;
    return strcmp(a->code.s, b->code.s) == 0 && strcmp(a->icon.s, b->icon.s) == 0 &&
           a->minor_units == b->minor_units && ma->has_created_by == mb->has_created_by &&
           memcmp(ma->created_by.bytes, mb->created_by.bytes, UUID_SIZE) == 0 &&
           ma->created_at == mb->created_at && ma->hlc == mb->hlc && ma->deleted == mb->deleted;
}

// кодує тестову валюту; викликач звільняє *out.
static void encode_test_currency(const Currency *c, uint8_t **out, size_t *len) {
    assert(currency_enc(c, out, len) == FONC_OK);
    assert(*out != NULL && *len > 0);
}

static void test_currency_ser_roundtrip(void) {
    Currency c = make_test_currency();
    uint8_t *payload;
    size_t len;
    encode_test_currency(&c, &payload, &len);

    assert(len == TEST_CURRENCY_ENCODED_SIZE);

    Currency out = {0};
    assert(currency_dec(&out, payload, len) == FONC_OK);
    assert(currency_eq(&c, &out));

    free(payload);
}

static void test_currency_ser_roundtrip_empty_icon(void) {
    Currency c = make_test_currency();
    c.icon.s[0] = '\0';
    uint8_t *payload;
    size_t len;
    encode_test_currency(&c, &payload, &len);

    Currency out = make_test_currency(); // іконка тут не порожня: декодер має її стерти
    assert(currency_dec(&out, payload, len) == FONC_OK);
    assert(out.icon.s[0] == '\0');
    assert(currency_eq(&c, &out));

    free(payload);
}

static void test_currency_ser_dec_rejects_empty_payload(void) {
    uint8_t buf[1] = {1};
    Currency out = {0};

    assert(currency_dec(&out, NULL, 0) == FONC_ERR_INTERNAL_DECODE_EMPTY_PAYLOAD);
    assert(currency_dec(&out, buf, 0) == FONC_ERR_INTERNAL_DECODE_EMPTY_PAYLOAD);
}

static void test_currency_ser_dec_rejects_unknown_version(void) {
    Currency c = make_test_currency();
    uint8_t *payload;
    size_t len;
    encode_test_currency(&c, &payload, &len);
    payload[0] = (uint8_t)(payload[0] + 1);

    Currency out = {0};
    assert(currency_dec(&out, payload, len) == FONC_ERR_INTERNAL_SER_VERSION_DRIFT);

    free(payload);
}

static void test_currency_ser_dec_rejects_unknown_metadata_version(void) {
    Currency c = make_test_currency();
    uint8_t *payload;
    size_t len;
    encode_test_currency(&c, &payload, &len);
    payload[len - METADATA_ENCODED_SIZE] = METADATA_VERSION + 1;

    Currency out = {0};
    assert(currency_dec(&out, payload, len) == FONC_ERR_INTERNAL_SER_VERSION_DRIFT);

    free(payload);
}

static void test_currency_ser_dec_fails_on_truncated_fields(void) {
    Currency c = make_test_currency();
    uint8_t *payload;
    size_t len;
    encode_test_currency(&c, &payload, &len);

    // обрізаємо всередині власних полів валюти (до початку метадати).
    size_t fields_end = len - METADATA_ENCODED_SIZE;
    for (size_t size = 1; size < fields_end; size++) {
        Currency out = {0};
        assert(currency_dec(&out, payload, size) == FONC_ERR_INTERNAL_DECODE_TRUNCATED);
    }

    free(payload);
}

static void test_currency_ser_dec_fails_on_truncated_metadata(void) {
    Currency c = make_test_currency();
    uint8_t *payload;
    size_t len;
    encode_test_currency(&c, &payload, &len);

    // обрізаємо всередині блоку метадати: помилку повертає metadata_dec.
    for (size_t size = len - METADATA_ENCODED_SIZE; size < len; size++) {
        Currency out = {0};
        assert(currency_dec(&out, payload, size) == FONC_ERR_INTERNAL_DECODE);
    }

    free(payload);
}

static void test_currency_ser_dec_rejects_trailing_bytes(void) {
    Currency c = make_test_currency();
    uint8_t *payload;
    size_t len;
    encode_test_currency(&c, &payload, &len);

    uint8_t *longer = calloc(1, len + 1);
    assert(longer != NULL);
    memcpy(longer, payload, len);

    Currency out = {0};
    assert(currency_dec(&out, longer, len + 1) == FONC_ERR_INTERNAL_DECODE_TRAILING);

    free(longer);
    free(payload);
}

static void test_currency_ser_dec_rejects_too_long_code(void) {
    // беремо справжній байт версії з коректного payload, щоб не дублювати константу.
    Currency c = make_test_currency();
    uint8_t *valid;
    size_t valid_len;
    encode_test_currency(&c, &valid, &valid_len);
    uint8_t version = valid[0];
    free(valid);

    // код на 11 символів не влазить у поле на CURRENCY_CODE_MAX + 1 байтів.
    uint8_t buf[128];
    FoncEncoder enc = {.data = buf, .cap = sizeof buf};
    fonc_enc_u8(&enc, version);
    fonc_enc_str(&enc, "TOOLONGCODE");
    fonc_enc_str(&enc, "");
    fonc_enc_u8(&enc, 2);
    metadata_enc_w(&enc, &c.metadata);
    assert(!enc.overflow);

    Currency out = {0};
    // зараз декодер не розрізняє «рядок задовгий» і «дані обрізані».
    assert(currency_dec(&out, buf, enc.len) == FONC_ERR_INTERNAL_DECODE_TRUNCATED);
}

void test_currency_ser(void) {
    test_currency_ser_roundtrip();
    test_currency_ser_roundtrip_empty_icon();
    test_currency_ser_dec_rejects_empty_payload();
    test_currency_ser_dec_rejects_unknown_version();
    test_currency_ser_dec_rejects_unknown_metadata_version();
    test_currency_ser_dec_fails_on_truncated_fields();
    test_currency_ser_dec_fails_on_truncated_metadata();
    test_currency_ser_dec_rejects_trailing_bytes();
    test_currency_ser_dec_rejects_too_long_code();
}
