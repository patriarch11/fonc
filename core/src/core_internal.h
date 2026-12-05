#ifndef FONC_CORE_INTERNAL_H
#define FONC_CORE_INTERNAL_H

#include <sqlite3.h>
#include <stdint.h>

#include "core.h"
#include "hlc.h"
#include "uuid.h"
#include "uuid_gen.h"

typedef char EntityId[64];

typedef enum {
    ENTITY_CURRENCY,
    ENTITY_ACCOUNT,
} Entity;

typedef enum {
    CREATE,
    UPDATE,
    DELETE,
} OpKind;

struct Core {
    sqlite3 *db;
    Uuid device_id;
    UuidGen uuid_gen;
    Hlc hlc;
};

FoncResult core_write_begin(Core *core, uint64_t *hlc);
FoncResult core_write_commit(Core *core, Entity entity, EntityId entity_id, OpKind kind,
                             const uint8_t *payload, size_t payload_len, uint64_t hlc);

#endif
