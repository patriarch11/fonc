#include "hlc.h"
#include <stdint.h>

#define COUNTER_BYTES 16

static uint64_t max_unit64(uint64_t a, uint64_t b) {
    return a > b ? a : b;
}

void hlc_observe(Hlc *hlc, uint64_t seen) {
    hlc->last = max_unit64(hlc->last, seen);
}

uint64_t hlc_next(Hlc *hlc, uint64_t now_ms) {
    hlc->last = max_unit64(now_ms << COUNTER_BYTES, hlc->last + 1);
    return hlc->last;
}

uint64_t hlc_time(uint64_t hlc) {
    return hlc >> COUNTER_BYTES;
}
