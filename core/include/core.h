#ifndef FONC_CORE_H
#define FONC_CORE_H

#include "api.h"
#include "uuid.h"

typedef struct Core Core;

FoncResult core_open(const char *db_path, Uuid device_id, Core **out);
// core тут очищаємо
FoncResult core_close(Core **core);

#endif
