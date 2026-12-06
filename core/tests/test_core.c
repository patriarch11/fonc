#include "api.h"
#include "core.h"
#include "tests.h"
#include "uuid.h"
#include "uuid_gen.h"
#include <assert.h>
#include <stdlib.h>

// 2026-12-04T00:00:00Z
#define NOW 1796342400000ull

static const uint8_t RND[10] = {0xFF, 1, 2, 3, 4, 5, 6, 7, 8, 9};

Core *open_test_core(void) {
    UuidGen gen = {0};

    Uuid device_id;
    uuid_generate(&gen, NOW, RND, &device_id);

    Core *core = NULL;
    FoncResult rc = core_open(":memory:", device_id, &core);

    assert(rc == FONC_OK && core != NULL);
    return core;
}

void close_test_core(Core **core) {
    FoncResult rc = core_close(core);

    assert(rc == FONC_OK);
    assert(*core == NULL);
}

static void test_core_lifecicle_correct_starts_and_ends(void) {
    Core *core = open_test_core();
    close_test_core(&core);
}

// покашо один жидінький тест, просто шоб подивиться шо запускається, поки свіфт не підключили
void test_core(void) {
    test_core_lifecicle_correct_starts_and_ends();
}
