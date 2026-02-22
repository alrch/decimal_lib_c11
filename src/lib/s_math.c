#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "include/s_decimal.h"

int s_add(s_decimal value_1, s_decimal value_2, s_decimal *result) {
  if (s_decimal_is_error(value_1) || s_decimal_is_error(value_2)) return 7;
  if (!result) return 8;
  int error = 0;
  int remainder_1 = 0, remainder_2 = 0, remainder = 0, scale;
  int scale_1 = s_scale_get(value_1);
  int scale_2 = s_scale_get(value_2);
  s_decimal tmp_value_1 = value_1;
  s_decimal tmp_value_2 = value_2;
  //  выравнивает степени и сохраняет остаток от степени, которая уменьшилась
  if (s_scale_align(&value_1, &value_2)) error = 9;
  scale = s_scale_get(value_1);
  if (scale_1 > scale)
    remainder_1 = s_find_remainder_after_align(tmp_value_1, scale_1 - scale);
  else if (scale_2 > scale) {
    remainder_2 = s_find_remainder_after_align(tmp_value_2, scale_2 - scale);
  }
  unsigned int sign_value_1 = s_sign_get(value_1);
  unsigned int sign_value_2 = s_sign_get(value_2);
  int sign = sign_value_1;
  if (!error && (s_is_inf(tmp_value_1) || s_is_inf(tmp_value_2)))
    error = 1;
  else if (sign_value_1 == sign_value_2) {
    int odin_v_yme = 0;
    remainder = remainder_1 + remainder_2;
    while ((odin_v_yme = s_add_support(value_1, value_2, result)) &&
           scale > 0) {
      scale--;
      remainder_1 = s_scale_decrease(&value_1, -1);
      remainder_2 = s_scale_decrease(&value_2, -1);
    }
    error = odin_v_yme;
    if (!error) remainder = remainder_1 + remainder_2;
  } else {
    s_sign_set(&tmp_value_1, 0);
    s_sign_set(&tmp_value_2, 0);
    remainder = remainder_1 - remainder_2;
    if (s_is_less(tmp_value_1, tmp_value_2)) {
      s_decimal tmp = value_1;
      value_1 = value_2;
      value_2 = tmp;
    }
    sign = s_sign_get(value_1);
    error = s_sub_support(value_1, value_2, result);
  }
  int rem_correction = 0;
  if (!error && abs(remainder) == 5) {
    if (scale_1 - scale > 1) {
      s_decimal tmp;
      for (int i = 0; rem_correction == 0 && i < scale_1 - scale - 1; i++) {
        rem_correction += s_remainder_10(tmp_value_1, &tmp);
        tmp_value_1 = tmp;
      }
      rem_correction = rem_correction > 0;
    }
    if (scale_2 - scale > 1) {
      s_decimal tmp;
      for (int i = 0; rem_correction == 0 && i < scale_2 - scale - 1; i++) {
        rem_correction += s_remainder_10(tmp_value_2, &tmp);
        tmp_value_2 = tmp;
      }
      rem_correction = rem_correction > 0;
    }
  }
  if (!error && remainder) {
    if (s_can_multiply_by_10(*result)) {
      s_decimal tmp_res, tmp_remainder;
      s_scale_increase(result, 1);
      tmp_remainder = (s_decimal){{abs(remainder)}};
      if (remainder < 0) s_sign_set(&tmp_remainder, 1);
      s_scale_set(&tmp_remainder, s_scale_get(*result));
      s_add(*result, tmp_remainder, &tmp_res);
      *result = tmp_res;
    } else {
      remainder = (remainder > 0) ? remainder + rem_correction
                                  : remainder - rem_correction;
      error = s_bank_rounding_decimal(result, remainder);
    }
  }
  if (error == 1) {
    *result = s_decimal_inf();
    error = (sign_value_1) ? 2 : 1;
  }
  if (error <= 2) s_sign_set(result, sign);
  return error;
}

int s_sub(s_decimal value_1, s_decimal value_2, s_decimal *result) {
  if (s_decimal_is_error(value_1) || s_decimal_is_error(value_2)) return 7;
  if (!result) return 8;
  s_sign_set(&value_2, !s_sign_get(value_2));
  return s_add(value_1, value_2, result);
}

int s_mul(s_decimal value_1, s_decimal value_2, s_decimal *result) {
  if (!result || s_decimal_is_error(value_1) || s_decimal_is_error(value_2))
    return 9;
  int error = 0;
  s_decimal_unify(&value_1);
  s_decimal_unify(&value_2);
  int sign = (s_sign_get(value_1) + s_sign_get(value_2)) % 2;
  *result = (s_decimal){{0}};
  if (s_is_inf(value_1) || s_is_inf(value_2)) {
    error = (sign) ? 2 : 1;
  } else if (s_zero_check_and_transform(&value_1) ||
             s_zero_check_and_transform(&value_2)) {
  } else {
    int scale = s_scale_get(value_1) + s_scale_get(value_2);
    int array29_1[SHORT_ARRAY_LEN] = {0};
    int array29_2[SHORT_ARRAY_LEN] = {0};
    int array59_res[LONG_ARRAY_LEN] = {0};

    s_from_decimal_to_array(value_1, array29_1);
    s_from_decimal_to_array(value_2, array29_2);
    s_mul_array(array29_1, array29_2, array59_res);
    error = s_array_to_decimal(array59_res, scale, sign, result);
  }
  return error;
}

int s_div(s_decimal value_1, s_decimal value_2, s_decimal *result) {
  if (!result || s_decimal_is_error(value_1) || s_decimal_is_error(value_2))
    return 9;
  int error = 0;
  s_decimal_unify(&value_1);
  s_decimal_unify(&value_2);
  int inf_1 = s_is_inf(value_1);
  int inf_2 = s_is_inf(value_2);
  int sign = (s_sign_get(value_1) + s_sign_get(value_2)) % 2;
  *result = (s_decimal){{0}};
  s_decimal tmp = value_2;
  s_sign_set(&tmp, 0);
  int division_by_one = s_is_equal(tmp, (s_decimal){{1}});

  if (s_zero_check_and_transform(&value_2)) {
    error = 3;
    *result = s_decimal_inf();
  } else if (s_zero_check_and_transform(&value_1) || (!inf_1 && inf_2)) {
  } else if (inf_1 && !inf_2) {
    error = (sign) ? 2 : 1;
    *result = s_decimal_inf();
  } else if (inf_1 && inf_2) {
    error = 8;
  } else if (division_by_one) {
    *result = value_1;
    s_sign_set(result, sign);
  } else {
    int scale_shift = s_scale_get(value_2) - s_scale_get(value_1);
    int dividend[LONG_ARRAY_LEN] = {0};
    int divisor[SHORT_ARRAY_LEN] = {0};
    s_from_decimal_to_array(value_1, dividend);
    s_from_decimal_to_array(value_2, divisor);
    int array_res[LONG_ARRAY_LEN] = {0};
    int scale = s_array_div(dividend, divisor, array_res, scale_shift);
    error = s_array_to_decimal(array_res, scale, sign, result);
  }
  return error;
}