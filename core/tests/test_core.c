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

static void test_core_open_and_core_close(void) {
    UuidGen gen = {0};

    Uuid device_id;
    uuid_generate(&gen, NOW, RND, &device_id);

    Core *core = NULL;
    int rc = core_open(":memory:", device_id, &core);

    assert(rc == FONC_OK);
    assert(core != NULL);

    rc = core_close(&core);

    assert(rc == FONC_OK);
    assert(core == NULL);
}

// покашо один жидінький тест, просто шоб подивиться шо запускається, поки свіфт не підключили
void test_core(void) {
    test_core_open_and_core_close();
}
