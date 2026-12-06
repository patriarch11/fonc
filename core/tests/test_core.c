#include "api.h"
#include "core.h"
#include "core_internal.h"
#include "db.h"
#include "tests.h"
#include "uuid.h"
#include "uuid_gen.h"
#include <assert.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdlib.h>

#define TEST_DB_PATH "build/test_core.sqlite"

static void test_core_close_not_fails_on_empty_core(void) {
    Core *core = NULL;
    assert(core_close(&core) == FONC_OK);
}

static void test_core_open_applies_migrations(void) {
    sqlite3 *db = open_test_db(false);
    int user_version_before = -1;
    sqlite3_stmt *st = NULL;

    int rc = db_prepare_args(db, &st, "PRAGMA user_version", "");
    assert(rc == SQLITE_OK);
    rc = sqlite3_step(st);
    assert(rc == SQLITE_ROW);
    user_version_before = sqlite3_column_int(st, 0);

    sqlite3_finalize(st);
    sqlite3_close_v2(db);
    assert(user_version_before == 0);

    Core *core = open_test_core(":memory:");

    rc = db_prepare_args(core->db, &st, "PRAGMA user_version", "");
    assert(rc == SQLITE_OK);
    rc = sqlite3_step(st);
    assert(rc == SQLITE_ROW);
    int user_version_after = sqlite3_column_int(st, 0);

    close_test_core(&core);
    assert(user_version_after == 1);
}

static void test_core_open_restores_last_hlc(void) {
    Core *core = open_test_core(TEST_DB_PATH);
    const uint64_t last_hlc = 1000;

    int rc = db_exec_args(
        core->db,
        "INSERT INTO oplog (device_id, seq, hlc, entity, entity_id, kind, payload)"
        "VALUES (?1, "
        "(SELECT COALESCE(MAX(seq), 0) FROM oplog WHERE device_id = ?1) + 1, "
        "?2, ?3, ?4, ?5, ?6)",
        "bItbtb", (void *)core->device_id.bytes, (size_t)UUID_SIZE, (int64_t)last_hlc, "test",
        (void *)core->device_id.bytes, (size_t)UUID_SIZE, "delete", (void *)NULL, 0);

    close_test_core(&core);
    assert(rc == SQLITE_DONE);

    core = open_test_core(TEST_DB_PATH);

    assert(core->hlc.last == last_hlc);
    close_test_core(&core);
    REMOVE_TEST_DB_FILES(TEST_DB_PATH);
}

void test_core(void) {
    test_core_close_not_fails_on_empty_core();
    test_core_open_applies_migrations();
    test_core_open_restores_last_hlc();
}
