#include <sqlite3.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "db.h"
#include "utils.h"
#include "uuid.h"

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

/**************************** обгортки над sqlite ***********************************/

static int bind_va(sqlite3_stmt *st, const char *spec, va_list ap) {
    int rc = SQLITE_OK;
    for (int i = 0; spec[i] != '\0' && rc == SQLITE_OK; i++) {
        int idx = i + 1;
        switch (spec[i]) {
        case 'i':
            rc = sqlite3_bind_int(st, idx, va_arg(ap, int));
            break;
        case 'I':
            rc = sqlite3_bind_int64(st, idx, va_arg(ap, int64_t));
            break;
        case 't': {
            const char *s = va_arg(ap, const char *);
            rc = s ? sqlite3_bind_text(st, idx, s, -1, SQLITE_TRANSIENT)
                   : sqlite3_bind_null(st, idx);
            break;
        }
        case 'b': {
            const void *p = va_arg(ap, const void *);
            size_t size = va_arg(ap, size_t);
            rc = sqlite3_bind_blob(st, idx, p, size, SQLITE_TRANSIENT);
            break;
        }
        case 'n':
            rc = sqlite3_bind_null(st, idx);
            break;
        default:
            rc = SQLITE_MISUSE;
        }
    }
    return rc;
}

static int prepare_va(sqlite3 *db, sqlite3_stmt **out, const char *sql, const char *spec,
                      va_list ap) {
    *out = NULL;
    sqlite3_stmt *st = NULL;

    int rc = sqlite3_prepare_v2(db, sql, -1, &st, NULL);
    if (rc == SQLITE_OK) rc = bind_va(st, spec, ap);
    if (rc != SQLITE_OK) {
        sqlite3_finalize(st);
        return rc;
    }

    *out = st;
    return SQLITE_OK;
}

/*
 * spec:
 * i - int
 * I - int64_t
 * t - char *
 * b - void *, size_t
 * n - null
 */
int db_prepare_args(sqlite3 *db, sqlite3_stmt **out, const char *sql, const char *spec, ...) {
    va_list ap;
    va_start(ap, spec);
    int rc = prepare_va(db, out, sql, spec, ap);
    va_end(ap);

    return rc;
}

/*
 * spec:
 * i - int
 * I - int64_t
 * t - char *
 * b - void *, size_t
 * n - null
 *
 * rc повертається як є sqlite, або SQLITE_DONE або SQLITE_ROW - у разі успіху
 * з помилками відповідно
 */
int db_exec_args(sqlite3 *db, const char *sql, const char *spec, ...) {
    va_list ap;
    va_start(ap, spec);

    sqlite3_stmt *st = NULL;
    int rc = prepare_va(db, &st, sql, spec, ap);
    if (rc == SQLITE_OK) rc = sqlite3_step(st);

    va_end(ap);
    sqlite3_finalize(st);

    return rc;
}

/**************************** хелпери для читання ***********************************/

FoncResult db_col_text(sqlite3_stmt *st, int i, char *buf, size_t buf_size) {
    const unsigned char *text = sqlite3_column_text(st, i);
    int text_len = sqlite3_column_bytes(st, i);
    if (text == NULL) {
        buf[0] = '\0';
        return FONC_OK;
    }
    if ((size_t)text_len >= buf_size) {
        return FONC_ERR_INTERNAL_DB_CORRUPT;
    }

    memcpy(buf, text, (size_t)text_len);
    buf[text_len] = '\0';

    return FONC_OK;
}

// Читає UUID з BLOB-колонки.
//   present != NULL: колонка може бути NULL, тоді *present = false і *out = нульовий UUID.
//   present == NULL: колонка обов'язкова, NULL вважається пошкодженими даними.
// Будь-яка довжина, крім UUID_SIZE, теж вважається пошкодженими даними.
FoncResult db_col_uuid(sqlite3_stmt *st, int i, Uuid *out, bool *present) {
    *out = (Uuid){0};
    if (present != NULL) {
        *present = false;
    }

    if (sqlite3_column_type(st, i) == SQLITE_NULL) {
        return present != NULL ? FONC_OK : FONC_ERR_INTERNAL_DB_CORRUPT;
    }

    const void *blob = sqlite3_column_blob(st, i);
    int len = sqlite3_column_bytes(st, i); // саме після column_blob
    if (blob == NULL || len != UUID_SIZE) {
        return FONC_ERR_INTERNAL_DB_CORRUPT;
    }

    memcpy(out->bytes, blob, UUID_SIZE);
    if (present != NULL) {
        *present = true;
    }
    return FONC_OK;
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
