#ifndef FONC_API_H
#define FONC_API_H

typedef enum {
    FONC_OK = 0,
    FONC_ERR_NOMEM,
    FONC_ERR_DB_OPEN,
    FONC_ERR_DB_MIGRATION,
    FONC_ERR_CLOSE,
} FoncResult;

#endif
