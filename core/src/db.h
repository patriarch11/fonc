#ifndef FONC_DB_H
#define  FONC_DB_H

#include <sqlite3.h>
#include <stddef.h>

#define DB_VERSION_TOO_NEW -1;

int db_open(const char *path, sqlite3 **out);
int db_migrate(sqlite3 *db);

#endif
