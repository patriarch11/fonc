#ifndef FONC_SER_MACRO_H
#define FONC_SER_MACRO_H

#include "ser.h"// IWYU pragma: keep


#define ENC_U64(enc, v, n) fonc_enc_u64(enc, v);
#define ENC_I64(enc, v, n) fonc_enc_i64(enc, v);
#define ENC_SIZE_T(enc, v, n) fonc_enc_size_t(enc, v);
#define ENC_U8(enc, v, n) fonc_enc_u8(enc, v);
#define ENC_BOOL(enc, v, n) fonc_enc_bool(enc, v);
#define ENC_UUID(enc, v, n) fonc_enc_uuid(enc, v);
#define ENC_RAW(enc, v, n) fonc_enc_raw(enc, v, n);
#define ENC_STR(enc, v, n) fonc_enc_str(enc, v);

#define DEC_U64(dec, out, n) (out = fonc_dec_u64(dec));
#define DEC_I64(dec, out, n) (out = fonc_dec_i64(dec));
#define DEC_SIZE_T(dec, out, n) (out =  fonc_dec_size_t(dec));
#define DEC_U8(dec, out, n) (out = fonc_dec_u8(dec));
#define DEC_BOOL(dec, out, n) (out = fonc_dec_bool(dec));
#define DEC_UUID(dec, out, n) (out = fonc_dec_uuid(dec));
#define DEC_RAW(dec, out, n) (fonc_dec_raw(dec, out, n));
#define DEC_STR(dec, out, n) (fonc_dec_str(dec, out, n));

#define X_ENC(ctx, obj, type, name, size) ENC_##type(ctx, (obj)->name, size)
#define X_DEC(ctx, obj, type, name, size) DEC_##type(ctx, (obj)->name, size)

#endif
