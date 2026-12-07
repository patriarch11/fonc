#include "currency.h"
#include "api.h"
#include "core_internal.h"
#include "currency_ser.h"
#include "db.h"
#include "hlc.h"
#include "oplog.h"
#include "uuid.h"
#include <sqlite3.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

static FoncResult currency_exists(Core *core, CurrencyCode code, bool *out) {
    int rc = db_exec_args(core->db, "SELECT 1 FROM currency WHERE code = ?1", "t", code.s);
    switch (rc) {
    case SQLITE_ROW:
        *out = true;
        break;
    case SQLITE_DONE:
        *out = false;
        break;
    default:
        return FONC_ERR_INTERNAL_DB_QUERY;
    }

    return FONC_OK;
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

    uint8_t *payload = NULL;
    size_t encoded;
    rc = currency_enc(&c, &payload, &encoded);
    if (rc != FONC_OK) {
        free(payload);
        return rc;
    }

    rc = oplog_begin(core);
    if (rc != FONC_OK) {
        free(payload);
        return rc;
    }

    // не читаємо точну причину констрейна, тому перевіряємо так
    bool exists;
    if ((rc = currency_exists(core, code, &exists)) != FONC_OK) {
        oplog_rollback(core);
        free(payload);
        return rc;
    }
    if (exists) {
        oplog_rollback(core);
        free(payload);
        return FONC_ERR_CURRENCY_EXISTS;
    }

    int db_rc = db_exec_args(
        core->db,
        "INSERT INTO currency"
        "(code, minor_units, icon, created_by, hlc, created_at, deleted)"
        "VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7)",
        "titbIIi", c.code.s, c.minor_units, c.icon.s, c.metadata.created_by.bytes,
        (size_t)UUID_SIZE, (int64_t)c.metadata.hlc, c.metadata.created_at, (int)c.metadata.deleted);

    if (db_rc != SQLITE_DONE) {
        oplog_rollback(core);
        free(payload);
        return FONC_ERR_INTERNAL_DB_QUERY;
    }

    rc = oplog_commit(core, ENTITY_CURRENCY, eid, OP_CREATE, payload, encoded, hlc);
    free(payload);
    return rc;
}

FoncResult currency_update(Core *core, CurrencyCode code, Icon icon, uint8_t minor_units);
