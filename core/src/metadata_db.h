#ifndef FONC_METADATA_DB_H
#define FONC_METADATA_DB_H

#include "api.h"
#include "db.h"
#include "metadata.h"
#include <sqlite3.h>
#include <stdint.h>

typedef struct {
    int created_by;
    int hlc;
    int created_at;
} MetadataCols;

static inline FoncResult metadata_read_db(sqlite3_stmt *st, Metadata *out, MetadataCols cols) {
    FoncResult rc = db_col_uuid(st, cols.created_by, &out->created_by, &out->has_created_by);
    if (rc != FONC_OK) {
        return rc;
    }

    out->created_at = (int64_t)sqlite3_column_int64(st, cols.created_at);
    out->hlc = (uint64_t)sqlite3_column_int64(st, cols.hlc);
    out->deleted = false; // видалені записи - не читаємо

    return FONC_OK;
}

#endif
