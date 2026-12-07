#ifndef FONC_METADATA_H
#define FONC_METADATA_H

#include <stdbool.h>
#include <stdint.h>

#include "uuid.h"

typedef struct {
    bool has_created_by;
    Uuid created_by;
    int64_t created_at;
    uint64_t hlc;
    bool deleted;
} Metadata;

#endif
