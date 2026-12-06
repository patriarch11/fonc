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
