#include <stdio.h>
#include <stdlib.h>

#include "include/s_decimal.h"

// upd 1 returns -1: mistake, 0: not zero, 1: if zero and puts all bits with 0
int s_zero_check_and_transform(s_decimal *src) {
  if (!src || s_decimal_is_error(*src)) return -1;
  int res = 0;
  if (!s_is_inf(*src) && src->bits[0] == 0 && src->bits[1] == 0 &&
      src->bits[2] == 0) {
    src->bits[3] = 0;
    res = 1;
  }
  return res;
}

// upd 1 inf
int s_is_equal(s_decimal value_1, s_decimal value_2) {
  if (s_decimal_is_error(value_1) || s_decimal_is_error(value_2)) return 0;
  s_decimal_unify(&value_1);
  s_decimal_unify(&value_2);
  int res = s_sign_get(value_1) == s_sign_get(value_2);
  int inf_1 = s_is_inf(value_1);
  int inf_2 = s_is_inf(value_2);
  if (inf_1 != inf_2) {
    res = 0;
  } else if (res) {
    if (s_scale_get(value_1) != s_scale_get(value_2)) res = 0;
    for (int i = 0; res && i <= MAX_BIT; i++) {
      res = s_bit_get(value_1, i) == s_bit_get(value_2, i);
    }
  }
  return res;
}

int s_is_not_equal(s_decimal value_1, s_decimal value_2) {
  return !s_is_equal(value_1, value_2);
}

// upd 1 inf
int s_is_less(s_decimal value_1, s_decimal value_2) {
  if (s_decimal_is_error(value_1) || s_decimal_is_error(value_2)) return 0;
  s_decimal_unify(&value_1);
  s_decimal_unify(&value_2);
  int inf_1 = s_is_inf(value_1);
  int inf_2 = s_is_inf(value_2);
  int sign_1 = s_sign_get(value_1);
  int sign_2 = s_sign_get(value_2);
  int res = -1;
  if (inf_1 != inf_2)
    res = inf_1 < inf_2;
  else if (sign_1 != sign_2)
    res = sign_1 > sign_2;
  else {
    s_scale_align(&value_1, &value_2);
    for (int i = MAX_BIT; res < 0 && i >= 0; i--) {
      int bit_1 = s_bit_get(value_1, i);
      int bit_2 = s_bit_get(value_2, i);
      if (bit_1 - bit_2 > 0)
        res = sign_1;
      else if (bit_1 - bit_2 < 0)
        res = !sign_1;
      else if (i == 0 && bit_1 == bit_2)
        res = 0;
    }
  }
  return res;
}

int s_is_less_or_equal(s_decimal value_1, s_decimal value_2) {
  return s_is_equal(value_1, value_2) || s_is_less(value_1, value_2);
}

int s_is_greater(s_decimal value_1, s_decimal value_2) {
  return !(s_is_less_or_equal(value_1, value_2));
}

int s_is_greater_or_equal(s_decimal value_1, s_decimal value_2) {
  return !(s_is_less(value_1, value_2));
}
