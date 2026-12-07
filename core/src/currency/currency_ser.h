#ifndef FONC_CURRENCY_INTERNAL_H
#define FONC_CURRENCY_INTERNAL_H

#include "currency.h"

FoncResult currency_enc(const Currency *c, uint8_t **out, size_t *recorded);
FoncResult currency_dec(Currency *c, const uint8_t *payload, size_t size);

#endif
