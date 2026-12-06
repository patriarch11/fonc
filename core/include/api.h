#ifndef FONC_API_H
#define FONC_API_H

typedef enum {
    FONC_OK = 0,
    // загальні помилки
    FONC_ERR_NOMEM,
    FONC_ERR_DB_OPEN,
    FONC_ERR_DB_MIGRATION,
    FONC_ERR_CLOSE,
    FONC_ERR_INTERNAL,
    FONC_ERR_HLC_RESTORE,
    FONC_ERR_TOO_BIG_ENTITY_ID,
    // помилки по валютам
    FONC_CURR_ERR_EXISTS,
    FONC_CURR_ERR_NOT_FOUND,

} FoncResult;

#endif
