// #include <stdio.h>

#include "include/s_decimal.h"

int s_floor(s_decimal value, s_decimal *result) {
  if (!result || s_decimal_is_error(value)) return 1;
  int sign = s_sign_get(value);
  s_decimal_unify(&value);
  s_decimal zero = {{0}};
  int error = 0;
  if (s_is_equal(value, zero)) {
    *result = zero;
    s_sign_set(result, sign);
  } else if (!s_sign_get(value)) {
    s_truncate(value, result);
  } else {
    s_truncate(value, result);
    s_decimal raznost = {{0}};
    s_sub(*result, value, &raznost);
    if (!s_is_equal(raznost, zero)) {
      s_decimal one = {{1, 0, 0, 0}};
      error = s_sub(*result, one, result);
    }
  }
  return error;
}

int s_round(s_decimal value, s_decimal *result) {
  if (!result || s_decimal_is_error(value)) return 1;
  s_decimal tmp_value = value;
  int sign = s_sign_get(value);
  // s_sign_set(&value, 0); // если добавить падают тесты с отрицательными
  // числами, не понимаю почему
  s_decimal_unify(&tmp_value);
  int error = 0;
  int error_1 = 0, error_2 = 0, error_3 = 0;
  int shift = s_scale_get(tmp_value);
  if (shift == 0) {
    *result = tmp_value;
    s_sign_set(result, sign);
  } else {
    s_decimal celaya_chast;
    s_decimal drobnaya_chast;
    s_decimal one = {{1, 0, 0, 0}};
    s_decimal half = {{5, 0, 0, 0}};
    s_scale_set(&half, 1);
    s_sign_set(&tmp_value, 1);  // КОСТЫЛЬ
    error_1 = s_truncate(tmp_value, &celaya_chast);
    error_2 = s_sub(tmp_value, celaya_chast, &drobnaya_chast);
    s_sign_set(&celaya_chast, 0);
    s_sign_set(&drobnaya_chast, 0);
    int bolshe_ili_ravno = s_is_greater_or_equal(drobnaya_chast, half);
    if (bolshe_ili_ravno) {
      error_3 = s_add(celaya_chast, one, result);
    } else {
      *result = celaya_chast;
    }
    s_scale_set(result, 0);
    s_sign_set(result, sign);
  }
  if (error_1 || error_2 || error_3) error = 1;
  return error;
}

int s_truncate(s_decimal value, s_decimal *result) {
  if (!result || s_decimal_is_error(value)) return 1;
  s_decimal_unify(&value);
  *result = value;
  int shift = -s_scale_get(*result);
  int error = s_scale_decrease(result, shift) == -1;
  return error;
}

int s_negate(s_decimal value, s_decimal *result) {
  if (!result || s_decimal_is_error(value)) return 1;
  int sign = s_sign_get(value);
  s_decimal_unify(&value);
  *result = value;
  // int sign = s_sign_get(value);
  s_sign_set(result, !sign);
  return 0;
}
