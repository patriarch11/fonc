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
    int rc;
    if ((rc = db_exec_args(core->db, "BEGIN", "")) != SQLITE_DONE) {
        fprintf(stderr, "core_write_begin: %s\n", sqlite3_errmsg(core->db));
        return FONC_ERR_INTERNAL;
    }

    *hlc = hlc_next(&core->hlc, now_ms());

    return FONC_OK;
}

FoncResult core_write_commit(Core *core, Entity entity, EntityId entity_id, OpKind kind,
                             const uint8_t *payload, size_t payload_len, uint64_t hlc) {
    int rc =
        db_exec_args(core->db,
                     "INSERT INTO oplog (device_id, seq, hlc, entity, entity_id, kind, payload)"
                     "VALUES (?1, "
                     "(SELECT COALESCE(MAX(seq), 0) FROM oplog WHERE device_id = ?1) + 1, "
                     "?2, ?3, ?4, ?5, ?6)",
                     "bItbtb", (void *)core->device_id.bytes, (size_t)UUID_SIZE, (int64_t)hlc,
                     entity_name(entity), (void *)entity_id.bytes, (size_t)entity_id.len,
                     opkind_name(kind), (void *)payload, payload_len);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "core_write_commit: insert_oplog: %s\n", sqlite3_errmsg(core->db));
        core_write_rollback(core);

        return FONC_ERR_INTERNAL;
    }

    if ((rc = db_exec_args(core->db, "COMMIT", "")) != SQLITE_DONE) {
        fprintf(stderr, "core_write_commit: commit: %s\n", sqlite3_errmsg(core->db));
        core_write_rollback(core);
        return FONC_ERR_INTERNAL;
    }

    return FONC_OK;
}

void core_write_rollback(Core *core) {
    int rc = db_exec_args(core->db, "ROLLBACK", ""); // ззовні покишо ігноримо
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "core_write_rollback: %s\n", sqlite3_errmsg(core->db));
    }
}
