#include <stdio.h>
#include "tests.h"

int main(void) {
    test_uuid();
    test_hlc();
    test_db();
    // test_account();
    puts("all tests passed");
    return 0;
}
