#ifndef FONC_CORE_INTERNAL_H
#define FONC_CORE_INTERNAL_H

#include <sqlite3.h>
#include <stdint.h>

#include "hlc.h"
#include "uuid.h"
#include "uuid_gen.h"

struct Core {
    sqlite3 *db;
    Uuid device_id;
    UuidGen uuid_gen;
    Hlc hlc;
};

#endif
