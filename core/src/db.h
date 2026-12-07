#ifndef FONC_DB_H
#define FONC_DB_H

#include "api.h"
#include "uuid.h"
#include <sqlite3.h>
#include <stdbool.h>
#include <stddef.h>

#define DB_VERSION_TOO_NEW -1;

int db_open(const char *path, sqlite3 **out);
int db_prepare_args(sqlite3 *db, sqlite3_stmt **out, const char *sql, const char *spec, ...);
int db_exec_args(sqlite3 *db, const char *sql, const char *spec, ...);
FoncResult db_col_text(sqlite3_stmt *st, int i, char *buf, size_t buf_size);
FoncResult db_col_uuid(sqlite3_stmt *st, int i, Uuid *out, bool *present);
int db_migrate(sqlite3 *db);

#endif
