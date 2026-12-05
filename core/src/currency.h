#ifndef FONC_CURRENCY_H
#define FONC_CURRENCY_H

#include <stdint.h>

#include "metadata.h"
#include "icon.h"

#define CURRENCY_CODE_MAX 8

typedef struct {
    char s[CURRENCY_CODE_MAX + 1];  // example: USD + \0
} CurrencyCode;


typedef struct {
    CurrencyCode code;
    Icon icon;
    uint8_t minor_units; // UAH: 0.00 - копійки 2, BTC 0.0000000 8
    Metadata metadata;
} Currency;

#endif
