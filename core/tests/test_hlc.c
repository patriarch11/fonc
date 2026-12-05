#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "hlc.h"
#include "tests.h"

#define HLC(ms, counter) (((uint64_t)(ms) << 16) | (uint64_t)(counter))
#define HLC_MS(h)        ((h) >> 16)
#define HLC_COUNTER(h)   ((h) & 0xFFFF)

static void test_first_tick_uses_clock(void) {
    Hlc h = {0};
    assert(hlc_next(&h, 1000) == HLC(1000, 0));
}

static void test_same_ms_increments_counter(void) {
    Hlc h = {0};
    assert(hlc_next(&h, 1000) == HLC(1000, 0));
    assert(hlc_next(&h, 1000) == HLC(1000, 1));
    assert(hlc_next(&h, 1000) == HLC(1000, 2));
}

static void test_clock_forward_resets_counter(void) {
    Hlc h = {0};
    hlc_next(&h, 1000);
    hlc_next(&h, 1000); // (1000, 1)
    assert(hlc_next(&h, 1005) == HLC(1005, 0));
}

static void test_clock_behind_keeps_time(void) {
    Hlc h = {0};
    hlc_next(&h, 1000); // (1000, 0)
    assert(hlc_next(&h, 998) == HLC(1000, 1));
}

static void test_observe_newer_remote(void) {
    Hlc h = {0};
    hlc_next(&h, 1000);
    hlc_observe(&h, HLC(2000, 5));               // чужа операція з майбутнього відносно нас
    assert(h.last == HLC(2000, 5));
    assert(hlc_next(&h, 1001) == HLC(2000, 6));  // наша наступна- гарантовано новіша
}

static void test_observe_older_remote_is_ignored(void) {
    Hlc h = {0};
    hlc_next(&h, 2000);                          // (2000, 0)
    hlc_observe(&h, HLC(1000, 9));
    assert(h.last == HLC(2000, 0));              // last не зменшився
}

// Сценарій «Монобанк»: годинник iPhone відстає на 2 хв від Mac.
static void test_causality_with_clock_skew(void) {
    const uint64_t mac_now    = 1796342400000ull;      // 10:00:00
    const uint64_t iphone_now = mac_now - 2 * 60 * 1000 + 40 * 1000; // 09:58:40 на годиннику iPhone

    Hlc mac = {0}, iphone = {0};

    uint64_t mac_op = hlc_next(&mac, mac_now);          // Mac перейменував рахунок
    hlc_observe(&iphone, mac_op);                        // iPhone отримав зміну
    uint64_t iphone_op = hlc_next(&iphone, iphone_now);  // і перейменував ще раз

    assert(iphone_op > mac_op);                          // правка iPhone перемагає
    assert(HLC_MS(iphone_op) == mac_now);
    assert(HLC_COUNTER(iphone_op) == 1);
}

static void test_counter_overflow_carries_into_ms(void) {
    Hlc h = {.last = HLC(1000, 0xFFFF)};
    assert(hlc_next(&h, 1000) == HLC(1001, 0));
}

static void test_always_monotonic(void) {
    const uint64_t clock[] = {1000, 1000, 999, 1500, 1200, 1200, 3000, 10, 3000};
    Hlc h = {0};
    uint64_t prev = 0;
    for (size_t i = 0; i < sizeof clock / sizeof clock[0]; i++) {
        if (i == 4) {
            hlc_observe(&h, HLC(2500, 3));
        }
        uint64_t cur = hlc_next(&h, clock[i]);
        assert(cur > prev);
        prev = cur;
    }
}

void test_hlc(void) {
    test_first_tick_uses_clock();
    test_same_ms_increments_counter();
    test_clock_forward_resets_counter();
    test_clock_behind_keeps_time();
    test_observe_newer_remote();
    test_observe_older_remote_is_ignored();
    test_causality_with_clock_skew();
    test_counter_overflow_carries_into_ms();
    test_always_monotonic();
}
