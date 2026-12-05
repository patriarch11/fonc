#include <sqlite3.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "db.h"
#include "utils.h"

int db_open(const char *path, sqlite3 **out) {
    *out = NULL;

    sqlite3 *db = NULL;

    int rc = sqlite3_open_v2(path, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "db_open(%s): %s\n", path, db ? sqlite3_errmsg(db) : sqlite3_errstr(rc));
        sqlite3_close_v2(db);
        return rc;
    }

    sqlite3_extended_result_codes(db, 1);

    sqlite3_busy_timeout(db, 2000); // ждем 2с, якшо у бази інше зʼєднання

    char *err = NULL;
    rc = sqlite3_exec(db,
                      "PRAGMA journal_mode = WAL;"
                      "PRAGMA foreign_keys = ON;",
                      NULL, NULL, &err);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "db_open(%s) pragma: %s\n", path, err ? err : sqlite3_errstr(rc));
        sqlite3_free(err);
        sqlite3_close_v2(db); // похуй + поїбать, як закрилось
        return rc;
    }

    *out = db;
    return rc;
}

/**************************** міграції ***********************************/

#include "001_init.sql.h"

static const char *const migrations[] = {
    migration_001_init,
};

int db_migrate(sqlite3 *db) {
    sqlite3_stmt *st = NULL;
    int rc = sqlite3_prepare_v2(db, "PRAGMA user_version", -1, &st, NULL);
    if (rc != SQLITE_OK) {
        return rc;
    }

    int version = 0;
    rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        version = sqlite3_column_int(st, 0);
        rc = SQLITE_OK;
    }
    if (rc != SQLITE_OK) {
        return rc;
    }
    sqlite3_finalize(st); // тоже покашо ігнорим

    if (version > (int)ARRAY_LEN(migrations)) { // пох на тайпкаст, на ios і мак все-одно вміститься
        return DB_VERSION_TOO_NEW;
    }

    for (size_t i = version; i < ARRAY_LEN(migrations); i++) {
        char pragma[64];
        snprintf(pragma, sizeof pragma, "PRAGMA user_version = %zu", i + 1);

        char *err = NULL;
        if ((rc = sqlite3_exec(db, "BEGIN", NULL, NULL, &err)) != SQLITE_OK ||
            (rc = sqlite3_exec(db, migrations[i], NULL, NULL, &err)) != SQLITE_OK ||
            (rc = sqlite3_exec(db, pragma, NULL, NULL, &err)) != SQLITE_OK ||
            (rc = sqlite3_exec(db, "COMMIT", NULL, NULL, &err)) != SQLITE_OK) {
            fprintf(stderr, "db_migrate(%03zu): %s\n", i + 1, err ? err : sqlite3_errstr(rc));
            sqlite3_free(err);
            sqlite3_exec(db, "ROLLBACK", NULL, NULL,
                         NULL); // тут теж пох, але треба чекнуть, шоб откатувалось якшо шо
            return rc;
        }
    }

    return SQLITE_OK;
}
