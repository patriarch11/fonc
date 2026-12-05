#include "core.h"
#include "api.h"
#include "core_internal.h"
#include "db.h"
#include "hlc.h"
#include "uuid.h"
#include "uuid_gen.h"
#include <inttypes.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void log_core_open(Uuid device_id, uint64_t last_hlc) {
    char buf[UUID_STRING_SIZE];
    uuid_to_string(device_id, buf);

    fprintf(stdout,
            "core_open:\n"
            "migrations applied\n"
            "device_id: %s\n"
            "last_hlc: %" PRIu64 "\n",
            buf, last_hlc);
}

static uint64_t now_ms(void) {
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static const char *entity_name(Entity e) {
    switch (e) {
    case ENTITY_CURRENCY:
        return "currency";
    case ENTITY_ACCOUNT:
        return "account";
    }
    return "unknown";
}

EntityId entity_id_from_uuid(Uuid id) {
    EntityId e = {.len = UUID_SIZE};
    memcpy(e.bytes, id.bytes, UUID_SIZE);
    return e;
}

FoncResult entity_id_from_str(const char *id, EntityId *out) {
    size_t len = strlen(id);
    if (len > ENTITY_ID_MAX) {
        return FONC_ERR_TOO_BIG_ENTITY_ID;
    }

    EntityId e = {.len = (uint8_t)len};
    memcpy(e.bytes, id, len);

    *out = e;
    return FONC_OK;
}

static const char *opkind_name(OpKind k) {
    switch (k) {
    case OP_CREATE:
        return "create";
    case OP_UPDATE:
        return "update";
    case OP_DELETE:
        return "delete";
    }
    return "unknown";
}

FoncResult core_open(const char *db_path, Uuid device_id, Core **out) {
    *out = NULL;

    Core *core = calloc(1, sizeof *core);
    if (core == NULL) {
        return FONC_ERR_NOMEM;
    }

    if (db_open(db_path, &core->db) != SQLITE_OK) {
        free(core);
        return FONC_ERR_DB_OPEN; //  потім змапимо точніше
    }

    if (db_migrate(core->db) != SQLITE_OK) {
        sqlite3_close_v2(core->db);
        free(core);
        return FONC_ERR_DB_MIGRATION;
    }

    // TODO: витягнути останній hlc з oplog

    core->device_id = device_id;

    log_core_open(device_id, core->hlc.last);

    *out = core;
    return FONC_OK;
}

FoncResult core_close(Core **core) {
    Core *c = *core;
    if (c == NULL) {
        return FONC_OK;
    }

    sqlite3_close_v2(c->db);
    free(c);

    *core = NULL;
    return FONC_OK;
}

FoncResult core_write_begin(Core *core, uint64_t *hlc) {
    char *err = NULL;
    int rc;
    if ((rc = sqlite3_exec(core->db, "BEGIN", NULL, NULL, &err)) != SQLITE_OK) {
        fprintf(stderr, "core_write_begin: %s\n", err ? err : sqlite3_errmsg(core->db));
        sqlite3_free(err);
        return FONC_ERR_INTERNAL;
    }

    *hlc = hlc_next(&core->hlc, now_ms());

    return FONC_OK;
}

FoncResult core_write_commit(Core *core, Entity entity, EntityId entity_id, OpKind kind,
                             const uint8_t *payload, size_t payload_len, uint64_t hlc) {
    sqlite3_stmt *st = NULL;

    int rc = sqlite3_prepare_v2(
        core->db,
        "INSERT INTO oplog (device_id, seq, hlc, entity, entity_id, kind, payload)"
        "VALUES (?1, (SELECT COALESCE(MAX(seq), 0) FROM oplog WHERE device_id = ?1) + 1, "
        "?2, ?3, ?4, ?5, ?6)",
        -1, &st, NULL);
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_blob(st, 1, core->device_id.bytes, UUID_SIZE, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int64(st, 2, hlc);
    if (rc == SQLITE_OK) rc = sqlite3_bind_text(st, 3, entity_name(entity), -1, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_blob(st, 4, entity_id.bytes, entity_id.len, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK) rc = sqlite3_bind_text(st, 5, opkind_name(kind), -1, SQLITE_TRANSIENT);
    if (rc == SQLITE_OK) rc = sqlite3_bind_blob(st, 6, payload, payload_len, SQLITE_TRANSIENT);

    if (rc != SQLITE_OK) {
        fprintf(stderr, "core_write_commit: prepare stmt: %s\n", sqlite3_errmsg(core->db));
        sqlite3_finalize(st);
        core_write_rollback(core);

        return FONC_ERR_INTERNAL;
    }

    rc = sqlite3_step(st);
    sqlite3_finalize(st);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "core_write_commit: step: %s\n", sqlite3_errmsg(core->db));
        core_write_rollback(core);

        return FONC_ERR_INTERNAL;
    }

    char *err = NULL;
    if ((rc = sqlite3_exec(core->db, "COMMIT", NULL, NULL, &err)) != SQLITE_OK) {
        fprintf(stderr, "core_write_commit: commit: %s\n", err ? err : sqlite3_errmsg(core->db));
        sqlite3_free(err);
        core_write_rollback(core);
        return FONC_ERR_INTERNAL;
    }

    return FONC_OK;
}

void core_write_rollback(Core *core) {
    sqlite3_exec(core->db, "ROLLBACK", NULL, NULL, NULL); // тут теж поки ігноримо
}
