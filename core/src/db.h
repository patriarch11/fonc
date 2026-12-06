#ifndef FONC_DB_H
#define FONC_DB_H

#include <sqlite3.h>
#include <stddef.h>

#define DB_VERSION_TOO_NEW -1;

int db_open(const char *path, sqlite3 **out);
int db_prepare_args(sqlite3 *db, sqlite3_stmt **out, const char *sql, const char *spec, ...);
int db_exec_args(sqlite3 *db, const char *sql, const char *spec, ...);
int db_migrate(sqlite3 *db);

#endif
