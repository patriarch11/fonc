#include "tests.h"
#include <stdio.h>

int main(void) {
    test_uuid_gen();
    test_hlc();
    test_db();
    test_core();
    test_oplog();
    puts("all tests passed");
    return 0;
}
