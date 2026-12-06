#include "api.h"
#include "core_internal.h"
#include "db.h"
#include "oplog.h"
#include "tests.h"
#include "uuid.h"
#include <assert.h>
#include <sqlite3.h>
#include <stddef.h>
#include <stdint.h>

static void test_oplog_begin_should_increase_hlc(void) {
    Core *core = open_test_core(":memory:");

    uint64_t prev_hlc = core->hlc.last;
    uint64_t next_hlc;

    FoncResult rc = oplog_begin(core, &next_hlc);

    assert(rc == FONC_OK);
    assert(next_hlc > prev_hlc);
    assert(core->hlc.last == next_hlc);

    oplog_rollback(core);
    close_test_core(&core);
}

static void test_oplog_commit_should_create_oplog_record(void) {
    Core *core = open_test_core(":memory:");
    uint64_t hlc;
    Uuid entity_id;

    assert(core_gen_id(core, &entity_id) == FONC_OK);
    assert(oplog_begin(core, &hlc) == FONC_OK);
    assert(oplog_commit(core, ENTITY_CURRENCY, entity_id_from_uuid(entity_id), OP_DELETE,
                        (void *)NULL, (size_t)0, hlc) == FONC_OK);

    assert(db_exec_args(core->db, "SELECT 1 FROM oplog WHERE entity_id = ?1", "b",
                        (void *)entity_id.bytes, (size_t)UUID_SIZE) == SQLITE_ROW);

    close_test_core(&core);
}

void test_oplog(void) {
    test_oplog_begin_should_increase_hlc();
    test_oplog_commit_should_create_oplog_record();
}
