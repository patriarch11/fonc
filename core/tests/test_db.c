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
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_text(st, 1, "UAH", -1, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_int(st, 2, 2);
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_int64(st, 3, 10000);
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_int64(st, 4, 10000);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(st) == SQLITE_DONE ? SQLITE_OK : sqlite3_errcode(db);
    sqlite3_finalize(st);

    assert(rc == SQLITE_OK);
}

// покашо один жидінький тест, просто шоб подивиться шо запускається, поки свіфт не підключили
void test_db(void) {
    test_db_migrate();
}
