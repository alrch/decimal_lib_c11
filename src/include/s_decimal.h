#ifndef DECIMAL
#define DECIMAL

#define MAX_SCALE 28
#define MAX_BIT 95
#define STRING_LENGTH 29 + 1 + 1 + 1
#define SHORT_ARRAY_LEN MAX_SCALE + 1
#define LONG_ARRAY_LEN (MAX_SCALE + 1) * 2 + 1

typedef struct {
  unsigned bits[4];
} s_decimal;

#include "s_compare.h"
#include "s_convert.h"
#include "s_helpers.h"
#include "s_math.h"
#include "s_other_functions.h"

int s_decimal_unify(s_decimal *value);
int s_decimal_is_error(s_decimal value);
int s_bit_get(s_decimal src, int bit);
int s_bit_set(s_decimal *dst, int pos, int bit);
int s_bit_left_shift(s_decimal *src, int shift);
int s_bit_find_highest(s_decimal val);

int s_sign_get(s_decimal src);
int s_sign_set(s_decimal *dst, int minus);

int s_scale_get(s_decimal src);
int s_scale_set(s_decimal *dst, int scale);
int s_scale_align(s_decimal *src_1, s_decimal *src_2);
int s_can_multiply_by_10(s_decimal value);
int s_scale_increase(s_decimal *src, int shift);
int s_scale_decrease(s_decimal *src, int shift);
int s_leading_zero_trim(s_decimal *src);
int s_multiple_10(s_decimal src, s_decimal *res);
int s_remainder_10(s_decimal src, s_decimal *res);

void s_decimal_to_string(s_decimal src, char *result);
s_decimal s_decimal_min(void);
s_decimal s_decimal_max(void);
s_decimal s_decimal_inf(void);
int s_is_inf(s_decimal value);

#endif