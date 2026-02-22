#include "include/s_decimal.h"

#include <stdint.h>
#include <stdlib.h>
// #include <string.h>

static int s_scale_align_support(s_decimal *src_1, s_decimal *src_2);

// upd 2; remove leading zeroes + check +-0
int s_decimal_unify(s_decimal *value) {
  return s_zero_check_and_transform(value) == -1 || s_leading_zero_trim(value);
}

// upd 2; check bits which should be empty and scale within range
int s_decimal_is_error(s_decimal value) {
  int error = 0;
  if (s_is_inf(value) == 0) {
    int scale = s_scale_get(value);
    if (!(0 <= scale && scale <= MAX_SCALE)) {
      error = 1;
    }
    // 0b01111111 00000000 11111111 11111111 = 0x7F00FFFF
    if ((value.bits[3] & 0x7F00FFFF) != 0) {
      error = 1;
    }
  }
  return error;
}

// upd 2
int s_bit_get(s_decimal src, int pos) {
  int result = -1;
  if (pos >= 0 && pos <= MAX_BIT)
    result = (src.bits[pos / 32] >> (pos % 32)) & 1u;
  return result;
}

// upd 2
int s_bit_set(s_decimal *dst, int pos, int bit) {
  if (!dst || pos / 32 >= 4) return 1;
  if (bit == 1) {
    dst->bits[pos / 32] |= (1u << (pos % 32));
  } else if (bit == 0) {
    dst->bits[pos / 32] &= ~(1u << (pos % 32));
  }
  return 0;
}

// upd 2
int s_bit_find_highest(s_decimal val) {
  int pos = -1;
  for (int i = MAX_BIT; i >= 0 && pos < 0; i--)
    if (s_bit_get(val, i)) pos = i;
  return pos;
}

// upd 2; *2^shift, shift is only positive
int s_bit_left_shift(s_decimal *src, int shift) {
  if (!src || shift < 0 || s_decimal_is_error(*src)) return 1;
  int error = s_bit_find_highest(*src) + shift > MAX_BIT;

  if (!error && shift != 0) {
    for (int i = 0; i < shift; i++) {
      int low_highest_bit = s_bit_get(*src, 31);
      int mid_highest_bit = s_bit_get(*src, 63);
      for (int j = 0; j < 3; j += 1) src->bits[j] <<= 1;
      if (low_highest_bit) s_bit_set(src, 32, 1);
      if (mid_highest_bit) s_bit_set(src, 64, 1);
    }
  }
  return error;
}

// upd 2
int s_sign_get(s_decimal src) { return (src.bits[3] >> 31) & 1; }

// upd 2
int s_sign_set(s_decimal *dst, int minus) {
  if (!dst) return 1;
  dst->bits[3] &= ~(1u << 31);
  dst->bits[3] |= ((unsigned)minus << 31);
  return 0;
}

// upd 2
int s_scale_get(s_decimal src) { return (src.bits[3] >> 16) & 0b11111111; }

// upd 2
int s_scale_set(s_decimal *dst, int scale) {
  if (!dst || scale < 0 || scale > MAX_SCALE) return 1;
  int minus = s_sign_get(*dst);
  dst->bits[3] = 0;
  dst->bits[3] |= (scale << 16);
  if (minus) s_sign_set(dst, 1);
  return 0;
}

// upd 2
int s_scale_align(s_decimal *src_1, s_decimal *src_2) {
  if (!(src_1 && src_2) || s_decimal_is_error(*src_1) ||
      s_decimal_is_error(*src_2))
    return 1;
  int error = 0;
  if (!s_is_inf(*src_1) && !s_is_inf(*src_2)) {
    s_decimal_unify(src_1);
    s_decimal_unify(src_2);
    int scale_1 = s_scale_get(*src_1);
    int scale_2 = s_scale_get(*src_2);
    if (scale_1 > scale_2)
      error = s_scale_align_support(src_1, src_2);
    else if (scale_1 < scale_2)
      error = s_scale_align_support(src_2, src_1);
  }
  return error;
}

// upd 2
static int s_scale_align_support(s_decimal *src_1, s_decimal *src_2) {
  int error = 0;
  int scale_1 = s_scale_get(*src_1);
  int scale_2 = s_scale_get(*src_2);
  while (!error && s_can_multiply_by_10(*src_2) && scale_1 != scale_2) {
    error = s_scale_increase(src_2, 1);
    scale_2++;
  }
  int diff = scale_1 - scale_2;
  if (!error && diff) {
    int remainder = s_scale_decrease(src_1, -diff);
    error = remainder == -1;
  }
  return error;
}

int s_can_multiply_by_10(s_decimal value) {
  s_decimal test;
  return !s_multiple_10(value, &test);
}

// upd 2; shift >= 0
int s_scale_increase(s_decimal *src, int shift) {
  if (!src || shift < 0 || s_decimal_is_error(*src)) return 1;
  int error = 0;
  int sign = s_sign_get(*src);
  if (!s_is_inf(*src)) {
    int scale_buffer = s_scale_get(*src) + shift;
    error = scale_buffer > MAX_SCALE;
    if (!error && shift) {
      while (!error && shift--) {
        s_decimal result;
        error = s_multiple_10(*src, &result);
        *src = result;
      }
      error = s_scale_set(src, scale_buffer);
    }
  }
  if (error <= 2) s_sign_set(src, sign);
  return error;
}

// upd 2; scale with -, returns remainder (-1 for error)
int s_scale_decrease(s_decimal *src, int shift) {
  if (!src || shift > 0 || s_decimal_is_error(*src)) return 1;
  int remainder = 0;
  if (!s_is_inf(*src)) {
    int scale_buffer = s_scale_get(*src) + shift;
    if (scale_buffer < 0) remainder = -1;
    if (remainder != -1 && shift) {
      if (s_scale_set(src, scale_buffer)) remainder = -1;
      while (remainder != -1 && shift++) {
        s_decimal result = *src;
        remainder = s_remainder_10(*src, &result);
        *src = result;
      }
    }
  }
  return remainder;
}

// upd 2
int s_leading_zero_trim(s_decimal *src) {
  if (!src || s_decimal_is_error(*src)) return 1;
  int error = 0;
  if (s_is_inf(*src) == 0) {
    s_decimal tmp;
    while (!error && s_scale_get(*src) > 0 && s_remainder_10(*src, &tmp) == 0) {
      error = s_scale_decrease(src, -1) == -1;
    }
  }
  return error;
}

int s_multiple_10(s_decimal src, s_decimal *result) {
  if (!result || s_decimal_is_error(src)) {
    return 1;
  }
  *result = (s_decimal){{0}};
  int error = 0;
  if (s_is_inf(src)) {
    *result = src;
  } else {
    s_decimal value_x8 = src;
    s_decimal value_x2 = src;
    error = s_bit_left_shift(&value_x8, 3) + s_bit_left_shift(&value_x2, 1);
    int carry = 0;
    for (int i = 0; !error && i <= MAX_BIT; i++) {
      int bit_x8 = s_bit_get(value_x8, i);
      int bit_x2 = s_bit_get(value_x2, i);
      int sum = bit_x8 + bit_x2 + carry;
      carry = sum / 2;
      s_bit_set(result, i, sum % 2);
    }
    if (carry) {
      error = 1;
    }
  }
  return error;
}

// big update with lower bits update when higher becomes 0
int s_remainder_10(s_decimal src, s_decimal *result) {
  if (!result || s_decimal_is_error(src)) return -1;
  *result = src;
  uint32_t remainder = 0;
  if (!s_is_inf(src)) {
    // Обрабатываем все биты, включая нулевые
    for (int i = 2; i >= 0; i--) {
      uint64_t tmp = (uint64_t)remainder << 32 | result->bits[i];
      result->bits[i] = (uint32_t)(tmp / 10);  // Всегда обновляем!
      remainder = (uint32_t)(tmp % 10);
    }
  }
  return (int32_t)remainder;
}

// 0.0000000000000000000000000001
s_decimal s_decimal_min(void) {
  s_decimal result = {{0x1, 0x0, 0x0, 0x1C0000}};
  return result;
}

// 79228162514264337593543950335
s_decimal s_decimal_max(void) {
  s_decimal result = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  return result;
}

// inf: all mantissa bits are 0 and exponent (16-23)= 0
s_decimal s_decimal_inf(void) {
  s_decimal result = {{0}};
  result.bits[3] |= 0xFF << 16;
  return result;
}

// returns -1: -inf, 0: not inf, 1: +inf
int s_is_inf(s_decimal value) {
  int res = value.bits[0] == 0 && value.bits[1] == 0 && value.bits[2] == 0;
  if (res) {
    if (s_sign_get(value)) {
      res = -1;
      s_sign_set(&value, 0);
    }
    res *= value.bits[3] == 0xFF << 16;
  }
  return res;
}
