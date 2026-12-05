#include <assert.h>
#include <string.h>

#include "tests.h"
#include "uuid_gen.h"

// 2026-12-04T00:00:00Z
#define T0 1796342400000ull

static const uint8_t RND[10] = {0xFF, 1, 2, 3, 4, 5, 6, 7, 8, 9};

static void test_version_and_variant(void) {
    UuidGen gen = {0};
    Uuid id;
    assert(uuid_generate(&gen, T0, RND, &id) == UUID_OK);
    assert((id.bytes[6] >> 4) == 7);   // v7
    assert((id.bytes[8] >> 6) == 0x2); // variant 10
    assert(uuid_timestamp_ms(id) == T0);
}

static void test_monotonic_same_ms(void) {
    UuidGen gen = {0};
    Uuid a, b;
    assert(uuid_generate(&gen, T0, RND, &a) == UUID_OK);
    assert(uuid_generate(&gen, T0, RND, &b) == UUID_OK);
    assert(uuid_cmp(a, b) < 0);
}

static void test_monotonic_clock_behind(void) {
    UuidGen gen = {0};
    Uuid a, b;
    assert(uuid_generate(&gen, T0, RND, &a) == UUID_OK);
    assert(uuid_generate(&gen, T0 - 1000, RND, &b) == UUID_OK);
    assert(uuid_cmp(a, b) < 0);
}

static void test_invalid_timestamp_keeps_state(void) {
    UuidGen gen = {0};
    Uuid a, b;
    assert(uuid_generate(&gen, T0, RND, &a) == UUID_OK);
    assert(uuid_generate(&gen, 1ull << 48, RND, &b) == UUID_ERR_TIMESTAMP);
    assert(uuid_eq(gen.last, a));
}

static void test_string_roundtrip(void) {
    UuidGen gen = {0};
    Uuid id, parsed;
    assert(uuid_generate(&gen, T0, RND, &id) == UUID_OK);

    char s[UUID_STRING_SIZE];
    uuid_to_string(id, s);
    assert(strlen(s) == 36);
    assert(s[8] == '-' && s[13] == '-' && s[18] == '-' && s[23] == '-');

    assert(uuid_from_string(s, strlen(s), &parsed) == UUID_OK);
    assert(uuid_eq(id, parsed));
}

static void test_parse_errors(void) {
    Uuid id;
    const char *bad_len = "0193a1b2-c3d4-7e5f-8a9b";
    const char *bad_char = "0193a1b2-c3d4-7e5f-8a9b-0c1d2e3f4a5z";
    assert(uuid_from_string(bad_len, strlen(bad_len), &id) == UUID_ERR_PARSE);
    assert(uuid_from_string(bad_char, strlen(bad_char), &id) == UUID_ERR_PARSE);
}

void test_uuid_gen(void) {
    test_version_and_variant();
    test_monotonic_same_ms();
    test_monotonic_clock_behind();
    test_invalid_timestamp_keeps_state();
    test_string_roundtrip();
    test_parse_errors();
}
