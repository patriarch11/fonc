#ifndef FONC_TESTS_H
#define FONC_TESTS_H

#include "core.h"
#include "db.h"
#include "uuid_gen.h"
#include <assert.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>

void test_uuid_gen(void);
void test_hlc(void);
void test_db(void);
void test_core(void);
void test_oplog(void);
void test_serializer(void);
void test_metadata_ser(void);
void test_currency_ser(void);

#define REMOVE_TEST_DB_FILES(path)                                                                 \
    do {                                                                                           \
        remove(path);                                                                              \
        remove(path "-wal");                                                                       \
        remove(path "-shm");                                                                       \
    } while (0)

// 2026-12-04T00:00:00Z
#define TEST_NOW_MS 1796342400000ull
static const uint8_t RND[10] = {0xFF, 1, 2, 3, 4, 5, 6, 7, 8, 9};

static inline sqlite3 *open_test_db(bool migrate) {
    sqlite3 *db = NULL;

    int rc = db_open(":memory:", &db);
    assert(rc == SQLITE_OK && db != NULL);

    if (migrate) {
        rc = db_migrate(db);
        assert(rc == SQLITE_OK);
    }

    return db;
}

static inline void close_test_db(sqlite3 *db) {
    int rc = sqlite3_close_v2(db);
    assert(rc == SQLITE_OK);
}

static inline Core *open_test_core(const char *db_path) {
    UuidGen gen = {0};

    Uuid device_id;
    uuid_generate(&gen, TEST_NOW_MS, RND, &device_id);

    Core *core = NULL;
    FoncResult rc = core_open(db_path, device_id, &core);

    assert(rc == FONC_OK && core != NULL);
    return core;
}

static inline void close_test_core(Core **core) {
    FoncResult rc = core_close(core);

    assert(rc == FONC_OK);
    assert(*core == NULL);
}

#endif
