#ifndef FONC_OPLOG_H
#define FONC_OPLOG_H

#include <stdint.h>
#include <stddef.h>

#include "uuid.h"
#include "api.h"
#include "core.h"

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


FoncResult oplog_begin(Core *core, uint64_t *hlc);
FoncResult oplog_commit(Core *core, Entity entity, EntityId entity_id, OpKind kind,
                             const uint8_t *payload, size_t payload_len, uint64_t hlc);
void oplog_rollback(Core *core);

#endif
