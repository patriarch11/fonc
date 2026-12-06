#ifndef FONC_TESTS_H
#define FONC_TESTS_H

#include "core.h"

Core *open_test_core(void);
void close_test_core(Core **core);

void test_uuid_gen(void);
void test_hlc(void);
void test_db(void);
void test_core(void);

#endif
