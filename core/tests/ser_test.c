#include "ser.h"
#include "tests.h"
#include "uuid.h"
#include "uuid_gen.h"
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint64_t u64_f;
    int64_t i64_f;
    uint8_t u8_f;
    bool bool_f;
    Uuid uuid_f;
    const char *str_f;

} TestEntity;

static TestEntity make_test_entity(void) {
    UuidGen gen = {0};

    Uuid uuid;
    uuid_generate(&gen, TEST_NOW_MS, RND, &uuid);

    return (TestEntity){
        .u64_f = 1232313999,
        .i64_f = -452346356,
        .u8_f = 10,
        .bool_f = true,
        .uuid_f = uuid,
        .str_f = "Hello World!",
    };
}

static void w_entity(FoncEncoder *enc, TestEntity e) {
    fonc_enc_u64(enc, e.u64_f);
    fonc_enc_i64(enc, e.i64_f);
    fonc_enc_u8(enc, e.u8_f);
    fonc_enc_bool(enc, e.bool_f);
    fonc_enc_uuid(enc, e.uuid_f);
    fonc_enc_str(enc, e.str_f);
}

void test_serialization_and_deserialization_correctness(void) {
    TestEntity e = make_test_entity();
    size_t e_size_pre_calc =
        U64_SIZE + U64_SIZE + U8_SIZE + U8_SIZE + UUID_SIZE + SIZE_T_SIZE + strlen(e.str_f);

    FoncEncoder enc_counter = {.data = NULL};

    w_entity(&enc_counter, e);

    size_t e_size = enc_counter.len;

    assert(e_size == e_size_pre_calc);

    uint8_t *payload = malloc(e_size);
    FoncEncoder enc = {.cap = e_size, .data = payload};

    w_entity(&enc, e);

    assert(!enc.overflow);
    assert(enc.len == e_size);

    TestEntity dec_e;
    char *dec_str_f = malloc(strlen(e.str_f) + 1);
    FoncDecoder dec = {.len = e_size, .data = payload};

    dec_e.u64_f = fonc_dec_u64(&dec);
    dec_e.i64_f = fonc_dec_i64(&dec);
    dec_e.u8_f = fonc_dec_u8(&dec);
    dec_e.bool_f = fonc_dec_bool(&dec);
    dec_e.uuid_f = fonc_dec_uuid(&dec);
    fonc_dec_str(&dec, dec_str_f, strlen(e.str_f) + 1);
    dec_e.str_f = dec_str_f;

    assert(!dec.error);
    assert(dec.pos == enc.len);
    assert(dec.pos == e_size);

    assert(e.u64_f == dec_e.u64_f);
    assert(e.i64_f == dec_e.i64_f);
    assert(e.u8_f == dec_e.u8_f);
    assert(e.bool_f == dec_e.bool_f);
    assert(uuid_eq(e.uuid_f, dec_e.uuid_f));
    assert(strcmp(e.str_f, dec_e.str_f) == 0);

    free(payload);
    free(dec_str_f);
}

// пока тупо 1 царь-тест на типічний сценарій використання
void test_serializer(void) {
    test_serialization_and_deserialization_correctness();
}
