#include "currency.h"
#include "api.h"
#include "core_internal.h"
#include "currency_ser.h"
#include "db.h"
#include "hlc.h"
#include "metadata_db.h"
#include "oplog.h"
#include "uuid.h"
#include <sqlite3.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

static FoncResult currency_exists(Core *core, CurrencyCode code, bool *out, bool *out_deleted) {
    sqlite3_stmt *st = NULL;

    int rc =
        db_prepare_args(core->db, &st, "SELECT deleted FROM currency WHERE code = ?1", "t", code.s);
    if (rc != SQLITE_OK) {
        sqlite3_finalize(st);
        return FONC_ERR_INTERNAL_DB_QUERY;
    }

    rc = sqlite3_step(st);
    if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
        sqlite3_finalize(st);
        return FONC_ERR_INTERNAL_DB_QUERY;
    }
    if (rc == SQLITE_DONE) {
        sqlite3_finalize(st);
        *out = false;
        *out_deleted = false;
        return FONC_OK;
    }

    int deleted = sqlite3_column_int(st, 0);

    *out = true;
    *out_deleted = deleted == 1;
    sqlite3_finalize(st);

    return FONC_OK;
}

typedef struct {
    int code;
    int icon;
    int minor_units;
    MetadataCols meta;
} CurrencyCols;

static FoncResult currency_read_db(sqlite3_stmt *st, Currency *out, CurrencyCols cols) {
    FoncResult frc = db_col_text(st, cols.code, out->code.s, sizeof out->code.s);
    if (frc != FONC_OK) {
        return frc;
    }

    out->minor_units = (uint8_t)sqlite3_column_int(st, cols.minor_units);

    frc = db_col_text(st, cols.icon, out->icon.s, sizeof out->icon.s);
    if (frc != FONC_OK) {
        return frc;
    }

    return metadata_read_db(st, &out->metadata, cols.meta);
}

FoncResult currency_add(Core *core, CurrencyCode code, Icon icon, uint8_t minor_units) {
    uint64_t hlc = core_next_hlc(core);
    Currency c = {
        .code = code,
        .icon = icon,
        .minor_units = minor_units,
        .metadata =
            {
                .created_at = hlc_time(hlc),
                .has_created_by = true,
                .created_by = core->device_id,
                .hlc = hlc,
                .deleted = false,
            },
    };

    EntityId eid;
    FoncResult rc = entity_id_from_str(c.code.s, &eid);
    if (rc != FONC_OK) {
        return rc;
    }

    rc = oplog_begin(core);
    if (rc != FONC_OK) {
        oplog_rollback(core);
        return rc;
    }

    uint8_t *payload = NULL;
    size_t encoded;
    rc = currency_enc(&c, &payload, &encoded);
    if (rc != FONC_OK) {
        oplog_rollback(core);
        return rc;
    }

    bool exists, deleted;
    if ((rc = currency_exists(core, code, &exists, &deleted)) != FONC_OK) {
        oplog_rollback(core);
        free(payload);
        return rc;
    }
    if (exists && !deleted) {
        oplog_rollback(core);
        free(payload);
        return FONC_ERR_CURRENCY_EXISTS;
    }

    int db_rc = db_exec_args(
        core->db,
        "INSERT INTO currency "
        "(code, minor_units, icon, created_by, hlc, created_at, deleted) "
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6, 0) "
        "ON CONFLICT (CODE) DO UPDATE SET "
        "minor_units = ?2, icon = ?3, created_by = ?4, hlc = ?5, created_at = ?6, deleted = 0",
        "titbII", c.code.s, c.minor_units, c.icon.s, c.metadata.created_by.bytes, (size_t)UUID_SIZE,
        (int64_t)c.metadata.hlc, c.metadata.created_at);

    if (db_rc != SQLITE_DONE) {
        oplog_rollback(core);
        free(payload);
        return FONC_ERR_INTERNAL_DB_QUERY;
    }

    rc = oplog_commit(core, ENTITY_CURRENCY, eid, OP_CREATE, payload, encoded, hlc);
    free(payload);
    return rc;
}

FoncResult currency_get(Core *core, CurrencyCode code, Currency *out) {

    sqlite3_stmt *st = NULL;
    int rc = db_prepare_args(core->db, &st,
                             "SELECT "
                             "code, minor_units, icon, created_by, hlc, created_at "
                             "FROM currency "
                             "WHERE code = ?1 AND deleted = 0",
                             "t", code.s);
    if (rc != SQLITE_OK) {
        sqlite3_finalize(st);
        return FONC_ERR_INTERNAL_DB_QUERY;
    }

    rc = sqlite3_step(st);
    if (rc == SQLITE_DONE) {
        sqlite3_finalize(st);
        return FONC_ERR_CURRENCY_NOT_FOUND;
    }
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(st);
        return FONC_ERR_INTERNAL_DB_QUERY;
    }

    CurrencyCols cols = {
        .code = 0,
        .minor_units = 1,
        .icon = 2,
        .meta =
            {
                .created_by = 3,
                .hlc = 4,
                .created_at = 5,
            },
    };
    FoncResult frc = currency_read_db(st, out, cols);
    sqlite3_finalize(st);
    return frc;
}

FoncResult currency_update(Core *core, CurrencyCode code, CurrencyPatch patch);
