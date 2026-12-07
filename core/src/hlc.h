#ifndef FONC_HLC_H
#define FONC_HLC_H

#include <stdint.h>

typedef struct {
    uint64_t last;
} Hlc;

void hlc_observe(Hlc *hlc, uint64_t seen);
uint64_t hlc_next(Hlc *hlc, uint64_t now_ms);
uint64_t hlc_time(uint64_t hlc);

#endif
