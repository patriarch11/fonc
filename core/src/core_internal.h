#ifndef FONC_CORE_INTERNAL_H
#define FONC_CORE_INTERNAL_H

#include <sqlite3.h>
#include <stdint.h>

#include "api.h"
#include "core.h"
#include "hlc.h"
#include "uuid.h"
#include "uuid_gen.h"

#define ENTITY_ID_MAX 16

typedef struct {
    uint8_t bytes[ENTITY_ID_MAX];
    uint8_t len;
} EntityId;

_Static_assert(UUID_SIZE <= ENTITY_ID_MAX, "UUID must fit into EntityId");

EntityId entity_id_from_uuid(Uuid id);
FoncResult entity_id_from_str(const char *id, EntityId *out);

typedef enum {
    ENTITY_CURRENCY,
    ENTITY_ACCOUNT,
} Entity;

typedef enum {
    OP_CREATE,
    OP_UPDATE,
    OP_DELETE,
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
void core_write_rollback(Core *core);

#endif
