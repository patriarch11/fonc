#ifndef FONC_METADATA_H
#define FONC_METADATA_H

#include <stdint.h>
#include <stdbool.h>

#include "hlc.h"
#include "uuid.h"

typedef struct {
    Uuid created_by;
    bool has_created_by;
    int64_t created_at;
    int64_t updated_at;
    bool has_updated_at;
    Hlc hlc;
} Metadata;

#endif
