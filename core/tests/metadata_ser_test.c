#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "metadata_ser.h"
#include "ser.h"
#include "tests.h"

// version 1 + has_created_by 1 + created_by 16 + created_at 8 + hlc 8 + deleted 1
#define METADATA_ENCODED_SIZE 35

// усі поля ненульові: якщо енкодер чи декодер забуде якесь поле, round-trip це покаже.
static Metadata make_test_metadata(void) {
    Metadata m = {
        .has_created_by = true,
        .created_at = (int64_t)TEST_NOW_MS,
        .hlc = ((uint64_t)TEST_NOW_MS << 16) | 7,
        .deleted = true,
    };
    for (size_t i = 0; i < UUID_SIZE; i++) {
        m.created_by.bytes[i] = (uint8_t)(0xA0 + i);
    }
    return m;
}

static bool metadata_eq(const Metadata *a, const Metadata *b) {
    return a->has_created_by == b->has_created_by &&
           memcmp(a->created_by.bytes, b->created_by.bytes, UUID_SIZE) == 0 &&
           a->created_at == b->created_at && a->hlc == b->hlc && a->deleted == b->deleted;
}

static size_t encode_metadata(const Metadata *m, uint8_t *buf, size_t cap) {
    FoncEncoder enc = {.data = buf, .cap = cap};
    metadata_enc_w(&enc, m);
    assert(!enc.overflow);
    return enc.len;
}

static void test_metadata_ser_counter_mode_gives_encoded_size(void) {
    Metadata m = make_test_metadata();
    FoncEncoder counter = {.data = NULL};

    metadata_enc_w(&counter, &m);

    assert(!counter.overflow);
    assert(counter.len == METADATA_ENCODED_SIZE);
}

static void test_metadata_ser_roundtrip(void) {
    Metadata m = make_test_metadata();
    uint8_t buf[64];
    size_t len = encode_metadata(&m, buf, sizeof buf);
    assert(len == METADATA_ENCODED_SIZE);

    Metadata out = {0};
    FoncDecoder dec = {.data = buf, .len = len};

    assert(metadata_dec(&dec, &out) == FONC_OK);
    assert(!dec.error);
    assert(dec.pos == len);
    assert(metadata_eq(&m, &out));
}

static void test_metadata_ser_roundtrip_without_created_by(void) {
    Metadata m = make_test_metadata();
    m.has_created_by = false;
    m.created_by = (Uuid){0};

    uint8_t buf[64];
    size_t len = encode_metadata(&m, buf, sizeof buf);

    Metadata out = make_test_metadata(); // навмисно не нулі: декодер має перезаписати
    FoncDecoder dec = {.data = buf, .len = len};

    assert(metadata_dec(&dec, &out) == FONC_OK);
    assert(metadata_eq(&m, &out));
}

static void test_metadata_ser_dec_rejects_unknown_version(void) {
    Metadata m = make_test_metadata();
    uint8_t buf[64];
    size_t len = encode_metadata(&m, buf, sizeof buf);
    buf[0] = METADATA_VERSION + 1;

    Metadata out = {0};
    FoncDecoder dec = {.data = buf, .len = len};

    assert(metadata_dec(&dec, &out) == FONC_ERR_INTERNAL_SER_VERSION_DRIFT);
}

static void test_metadata_ser_dec_fails_on_empty(void) {
    uint8_t buf[1] = {0};
    Metadata out = {0};
    FoncDecoder dec = {.data = buf, .len = 0};

    assert(metadata_dec(&dec, &out) == FONC_ERR_INTERNAL_DECODE);
    assert(dec.error);
}

static void test_metadata_ser_dec_fails_on_truncated(void) {
    Metadata m = make_test_metadata();
    uint8_t buf[64];
    size_t len = encode_metadata(&m, buf, sizeof buf);

    // обрізаємо по одному байту з кінця: кожна неповна довжина має дати помилку.
    for (size_t cut = 1; cut < len; cut++) {
        Metadata out = {0};
        FoncDecoder dec = {.data = buf, .len = len - cut};
        assert(metadata_dec(&dec, &out) == FONC_ERR_INTERNAL_DECODE);
    }
}

static void test_metadata_ser_enc_overflows_small_buffer(void) {
    Metadata m = make_test_metadata();
    uint8_t buf[10];
    FoncEncoder enc = {.data = buf, .cap = sizeof buf};

    metadata_enc_w(&enc, &m);

    assert(enc.overflow);
    assert(enc.len <= enc.cap);
}

void test_metadata_ser(void) {
    test_metadata_ser_counter_mode_gives_encoded_size();
    test_metadata_ser_roundtrip();
    test_metadata_ser_roundtrip_without_created_by();
    test_metadata_ser_dec_rejects_unknown_version();
    test_metadata_ser_dec_fails_on_empty();
    test_metadata_ser_dec_fails_on_truncated();
    test_metadata_ser_enc_overflows_small_buffer();
}
