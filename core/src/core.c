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

uint64_t core_now_ms(void) {
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

uint64_t core_next_hlc(Core *core) {
    return hlc_next(&core->hlc, core_now_ms());
}

FoncResult core_open(const char *db_path, Uuid device_id, Core **out) {
    *out = NULL;

    Core *core = calloc(1, sizeof *core);
    if (core == NULL) {
        return FONC_ERR_NOMEM;
    }

    if (db_open(db_path, &core->db) != SQLITE_OK) {
        free(core);
        return FONC_ERR_INTERNAL_DB_OPEN; //  потім змапимо точніше
    }

    if (db_migrate(core->db) != SQLITE_OK) {
        sqlite3_close_v2(core->db);
        free(core);
        return FONC_ERR_INTERNAL_MIGRATION;
    }

    sqlite3_stmt *st = NULL;
    int hlc_rc = db_prepare_args(core->db, &st, "SELECT COALESCE(MAX(hlc), 0) FROM oplog", "");
    if (hlc_rc == SQLITE_OK) hlc_rc = sqlite3_step(st);
    if (hlc_rc == SQLITE_ROW) hlc_observe(&core->hlc, (uint64_t)sqlite3_column_int64(st, 0));
    sqlite3_finalize(st);

    if (hlc_rc != SQLITE_ROW) {
        fprintf(stderr, "core_open: restore hlc: %s\n", sqlite3_errmsg(core->db));
        core_close(&core);
        return FONC_ERR_INTERNAL_HLC;
    }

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

FoncResult core_gen_id(Core *core, Uuid *out) {
    uint8_t rnd[10];
    arc4random_buf(rnd, sizeof rnd);

    return uuid_generate(&core->uuid_gen, core_now_ms(), rnd, out) == UUID_OK
               ? FONC_OK
               : FONC_ERR_INTERNAL_IDGEN;
}
