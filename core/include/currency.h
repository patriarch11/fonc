#ifndef FONC_CURRENCY_H
#define FONC_CURRENCY_H

#include <stddef.h>
#include <stdint.h>

#include "api.h"
#include "core.h"
#include "icon.h"
#include "metadata.h"

#define CURRENCY_CODE_MAX 8

typedef struct {
    char s[CURRENCY_CODE_MAX + 1]; // example: USD + \0
} CurrencyCode;

typedef struct {
    CurrencyCode code;
    Icon icon;
    uint8_t minor_units; // UAH: 0.00 - копійки 2, BTC 0.0000000 8
    Metadata metadata;
} Currency;

FoncResult currency_add(Core *core, CurrencyCode code, Icon icon, uint8_t minor_units);
FoncResult currency_get(Core *core, CurrencyCode code, Currency *out);

typedef struct {
    bool has_icon;
    Icon icon;
    bool has_minor_units;
    uint8_t minor_units;
} CurrencyPatch;
FoncResult currency_update(Core *core, CurrencyCode code, CurrencyPatch patch);

FoncResult currency_delete(Core *core, CurrencyCode code);
FoncResult currency_list(Core *core, Currency **out, size_t *count);
void currency_list_free(Currency *list);

#endif
