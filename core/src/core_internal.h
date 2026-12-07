#ifndef FONC_CORE_INTERNAL_H
#define FONC_CORE_INTERNAL_H

#include <sqlite3.h>
#include <stdint.h>

#include "api.h"
#include "hlc.h"
#include "uuid.h"
#include "uuid_gen.h"

struct Core {
    sqlite3 *db;
    Uuid device_id;
    UuidGen uuid_gen;
    Hlc hlc;
};

uint64_t core_now_ms(void);
uint64_t core_next_hlc(struct Core *core);
FoncResult core_gen_id(struct Core *core, Uuid *out);

#endif
