#include <math.h>
#include <stdint.h>
#include <string.h>

#include "include/s_decimal.h"
#define FLOAT_PRECISION 7
#define DECIMAL_MAX 7.922816e+28f
#define MAX_SCALE 28

int s_from_int_to_decimal(int src, s_decimal *dst) {
  int error = (!dst);
  if (!error) {
    dst->bits[1] = 0;
    dst->bits[2] = 0;
    dst->bits[3] = 0;
    if (src < 0) {
      s_sign_set(dst, 1);
      src *= -1;
    }
    dst->bits[0] = (unsigned)src;
  }
  return error;
}

int s_from_decimal_to_int(s_decimal src, int *dst) {
  if (s_decimal_is_error(src) || !dst) return 1;
  int scale = s_scale_get(src);
  int error = s_scale_decrease(&src, -scale) == -1;
  if (!error && (src.bits[1] != 0 || src.bits[2] != 0)) {
    error = 1;
  } else if (!error) {
    *dst = (unsigned)src.bits[0];
    if (s_sign_get(src)) {
      *dst *= -1;
    }
  }
  return error;
}

int s_from_float_to_decimal(float src, s_decimal *dst) {
  if (!dst || isnan(src) || isinf(src)) return 1;
  dst->bits[0] = dst->bits[1] = dst->bits[2] = dst->bits[3] = 0;
  if (src == 0.0f) return 0;
  if ((fabsf(src) < 1e-28f && fabsf(src) > 0) || fabsf(src) >= DECIMAL_MAX)
    return 1;
  int error = 0, minus = 0;
  if (src < 0) {
    src = -1 * src;
    minus = 1;
  }
  unsigned long long int celaya_chast_chisla = (long long int)src;
  float src_tmp = src;
  unsigned int kol_cifr = (src_tmp > 0 && src_tmp < 1) ? 0 : 1;
  while (src_tmp / 10 > 1) {
    src_tmp /= 10;
    kol_cifr++;
  }
  s_decimal value_1 = {{0}};
  s_decimal value_2 = {{0, 0, 0, 0}};
  if (kol_cifr < 7) {
    double tmp_drob = src - celaya_chast_chisla;
    unsigned int drobnaya_chast_chisla =
        (unsigned int)round(tmp_drob * pow(10, (FLOAT_PRECISION - kol_cifr)));
    value_2 = (s_decimal){
        {drobnaya_chast_chisla, 0, 0, (FLOAT_PRECISION - kol_cifr) << 16}};
    value_1 = (s_decimal){{celaya_chast_chisla, 0, 0, 0}};
  } else if (kol_cifr > 7) {
    double src_temp = src;
    while (src_temp > 1) {
      src_temp /= 10.0;
    }
    celaya_chast_chisla = (unsigned long int)round(src_temp * 1e7);
    s_decimal value_1_tmp = (s_decimal){{celaya_chast_chisla, 0, 0, 0}};
    for (int i = 0; i <= 21; ++i) {
      s_mul(value_1_tmp, (s_decimal){{10}}, &value_1);
      value_1_tmp = value_1;
    }
    s_scale_set(&value_1, 29 - kol_cifr);
  } else {
    unsigned long int tmp =
        (unsigned long int)((src - celaya_chast_chisla) * 10);
    if (tmp >= 5) celaya_chast_chisla++;
    value_1 = (s_decimal){{celaya_chast_chisla, 0, 0, 0}};
  }
  if (s_add(value_1, value_2, dst)) error = 1;
  if (minus == 1) s_sign_set(dst, minus);
  s_decimal_unify(dst);
  return error;
}

int s_from_decimal_to_float(s_decimal src, float *dst) {
  if (s_decimal_is_error(src) || !dst) return 1;
  int error = 0;
  if (src.bits[0] == 0 && src.bits[1] == 0 && src.bits[2] == 0) {
    // Отдельно обрабатываем 0 и -0
    int sign = s_sign_get(src);
    if (sign == 1) {
      *dst = -0.0;
    } else {
      *dst = 0.0;
    }
  } else {
    // перевод из двоичной системы счисления в десятичную
    long double tmp = 0.0;
    for (int i = 0; i < 96; ++i) {
      if (s_bit_get(src, i) != 0) {
        tmp = tmp + pow(2.0, i);  // двоичный сдвиг точнее и быстрее (1U << i)
      }
    }
    // учитываем степень
    int scale = s_scale_get(src);
    long double scale_ten = (long double)pow(10, scale);
    tmp = tmp / scale_ten;
    // учитываем знак
    int sign = s_sign_get(src);
    if (sign == 1) {
      tmp = -1.0 * tmp;
    }
    *dst = 0.0;
    *dst = (float)tmp;
  }

  return error;
}
