#include <assert.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "db.h"
#include "tests.h"

static void test_db_migrate_creates_currency_table(void) {
    sqlite3 *db = open_test_db(true);

    int rc = db_exec_args(db,
                          "INSERT INTO currency (code, minor_units, hlc, created_at, icon) VALUES "
                          "(?1, ?2, ?3, ?4, ?5)",
                          "tiIIt", "TEST", 2, (int64_t)10000, (int64_t)10000, "icon");

    close_test_db(db);
    assert(rc == SQLITE_DONE);
}

static void test_db_prepare_args_binds_params(void) {
    sqlite3 *db = open_test_db(false);

    const uint8_t blob[2] = {0xAB, 0xCD};
    sqlite3_stmt *st = NULL;
    int rc = db_prepare_args(db, &st, "SELECT ?1, ?2, ?3, ?4, ?5", "tiIbn", "UAH", 2,
                             (int64_t)10000, (const void *)blob, (size_t)2);
    assert(rc == SQLITE_OK);

    char *sql = sqlite3_expanded_sql(st);
    assert(strcmp(sql, "SELECT 'UAH', 2, 10000, x'abcd', NULL") == 0);
    sqlite3_free(sql);

    sqlite3_finalize(st);
    close_test_db(db);
}

static void test_db_exec_args_returns_step_code(void) {
    sqlite3 *db = open_test_db(true);

    int plain = db_exec_args(db,
                             "INSERT INTO currency (code, minor_units, hlc, created_at, icon) "
                             "VALUES (?1, ?2, ?3, ?4, ?5)",
                             "tiIIt", "TEST", 2, (int64_t)10000, (int64_t)10000, "icon");

    int returning = db_exec_args(
        db,
        "INSERT INTO currency (code, minor_units, hlc, created_at, icon) VALUES (?1, ?2, "
        "?3, ?4, ?5) RETURNING code",
        "tiIIt", "USD", 2, (int64_t)10000, (int64_t)10000, "icon");

    sqlite3_close_v2(db);
    assert(plain == SQLITE_DONE);
    assert(returning == SQLITE_ROW);
}

// покашо пару жидіньких тестів, просто шоб подивиться шо запускається, поки свіфт не підключили
void test_db(void) {
    test_db_migrate_creates_currency_table();
    test_db_prepare_args_binds_params();
    test_db_exec_args_returns_step_code();
}
