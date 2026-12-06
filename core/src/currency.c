#include "currency.h"
#include "api.h"
#include "core_internal.h"
#include "oplog.h"
#include <sqlite3.h>
#include <stdint.h>

_Static_assert(CURRENCY_CODE_MAX <= ENTITY_ID_MAX, "currency code must fit into EntityId");
// static int bind_currency_code(sqlite3_stmt *st, int i, CurrencyCode code) {
//     return sqlite3_bind_text(st, i, code.s, -1, SQLITE_TRANSIENT);
// }
// static int bind_currency_icon(sqlite3_stmt *st, int i, Icon icon) {
//     return sqlite3_bind_text(st, i, icon.s, -1, SQLITE_TRANSIENT);
// }
// static int bind_currency_minor_units(sqlite3_stmt *st, int i, uint8_t units) {
//     return sqlite3_bind_int(st, i, units);
// }
//
// static FoncResult currency_exists(Core *core, CurrencyCode code, bool *exists) {
//     sqlite3_stmt *st = NULL;
//
//     int rc = sqlite3_prepare_v2(core->db, "SELECT 1 FROM currency WHERE code = ?1", -1, &st,
//     NULL);
//
//     if (rc == SQLITE_OK) rc = bind_currency_code(st, 1, code);
//     if (rc == SQLITE_OK) rc = sqlite3_step(st);
//
//     switch (rc) {
//     case SQLITE_ROW:
//         *exists = true;
//         rc = SQLITE_OK;
//         break;
//     case SQLITE_DONE:
//         rc = SQLITE_OK;
//         break;
//     default:
//         break;
//     }
//
//     sqlite3_finalize(st);
//     return rc == SQLITE_OK ? FONC_OK : FONC_ERR_INTERNAL;
// }

// FoncResult currency_add(Core *core, CurrencyCode code, Icon icon, uint8_t minor_units) {
//     bool exists;
//     FoncResult fonc_rc = currency_exists(core, code, &exists);
//     if (fonc_rc != FONC_OK) return fonc_rc;
//     if (exists) return FONC_CURR_ERR_EXISTS;
//
//     uint64_t hlc;
//     fonc_rc = core_write_begin(core, &hlc);
//     if (fonc_rc != FONC_OK) return fonc_rc;
//
//     // sqlite3_stmt *st = NULL;
//     // int rc = sqlite3_prepare_v2(
//     //     core->db,
//     //     "INSERT INTO currency (code, minor_units, hlc, created_at) VALUES (?1, ?2, ?3, ?4)",
//     -1,
//     //     &st, NULL);
//
//     return FONC_OK;
// }
