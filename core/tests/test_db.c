#include <assert.h>
#include <sqlite3.h>

#include "db.h"
#include "tests.h"

static void test_db_migrate(void) {
    sqlite3 *db = NULL;
    db_open(":memory:", &db);

    db_migrate(db);

    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(
        db, "INSERT INTO currency (code, minor_units, hlc, created_at) VALUES (?1, ?2, ?3, ?4)", -1,
        &st, NULL);
    if (rc == SQLITE_OK) rc = sqlite3_bind_text(st, 1, "UAH", -1, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int(st, 2, 2);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int64(st, 3, 10000);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int64(st, 4, 10000);
    if (rc == SQLITE_OK) rc = sqlite3_step(st) == SQLITE_DONE ? SQLITE_OK : sqlite3_errcode(db);
    sqlite3_finalize(st);
    sqlite3_close_v2(db);

    assert(rc == SQLITE_OK);
}

static void test_db_prepare_args(void) {
    sqlite3 *db = NULL;
    db_open(":memory:", &db);
    db_migrate(db);

    sqlite3_stmt *st = NULL;
    int rc = db_prepare_args(
        db, &st,
        "INSERT INTO currency (code, minor_units, hlc, created_at) VALUES (?1, ?2, ?3, ?4)", "tiII",
        "UAH", 2, 10000, 10000);
    if (rc == SQLITE_OK) rc = sqlite3_step(st);
    sqlite3_finalize(st);

    assert(rc == SQLITE_DONE);

    rc = db_prepare_args(db, &st,
                         "INSERT INTO currency (code, minor_units, hlc, created_at) VALUES (?1, "
                         "?2, ?3, ?4) RETURNING code",
                         "tiII", "USD", 2, 10000, 10000);
    if (rc == SQLITE_OK) rc = sqlite3_step(st);
    sqlite3_finalize(st);
    sqlite3_close_v2(db);

    assert(rc == SQLITE_ROW);
}

static void test_db_exec_args(void) {
    sqlite3 *db = NULL;
    db_open(":memory:", &db);
    db_migrate(db);

    int rc = db_exec_args(
        db, "INSERT INTO currency (code, minor_units, hlc, created_at) VALUES (?1, ?2, ?3, ?4)",
        "tiII", "UAH", 2, 10000, 10000);

    assert(rc == SQLITE_DONE);

    rc = db_exec_args(db,
                      "INSERT INTO currency (code, minor_units, hlc, created_at) VALUES (?1, ?2, "
                      "?3, ?4) RETURNING code",
                      "tiII", "USD", 2, 10000, 10000);

    sqlite3_close_v2(db);

    assert(rc == SQLITE_ROW);
}

// покашо пару жидіньких тестів, просто шоб подивиться шо запускається, поки свіфт не підключили
void test_db(void) {
    test_db_migrate();
    test_db_prepare_args();
    test_db_exec_args();
}
