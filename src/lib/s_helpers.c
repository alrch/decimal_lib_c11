#include <stdint.h>
// #include <stdio.h>
#include <stdlib.h>
// #include <string.h>

#include "include/s_decimal.h"

static void s_big_to_small_array(int *big_array, int *small_array, int *scale);
static int s_array_length_from_start(const int *array, int array_length);
static void s_bank_rounding_array(int *array, int round_idx);
static void s_rotate_array(int *array, int array_length);
static int s_arr_is_equal_or_more(const int *array_1, const int *array_2,
                                  int array_len_1, int array_len_2);
static int s_array_div_partial(int *array, int *divisor, int *array_len,
                               int divisor_length);
static void s_resize_array_with_leading_zeroes(int *array, int *array_len);

int s_add_support(s_decimal value_1, s_decimal value_2, s_decimal *result) {
  *result = (s_decimal){{0}};
  unsigned int sign_value_1 = s_sign_get(value_1);
  unsigned int scale_value_1 = s_scale_get(value_1);
  unsigned odin_v_yme = 0;
  for (int i = 0, bit; i <= MAX_BIT; ++i) {
    unsigned int tmp =
        s_bit_get(value_1, i) + s_bit_get(value_2, i) + odin_v_yme;
    bit = tmp % 2;
    odin_v_yme = tmp / 2;
    s_bit_set(result, i, bit);
  }
  s_sign_set(result, sign_value_1);
  s_scale_set(result, scale_value_1);
  return odin_v_yme;
}

int s_sub_support(s_decimal value_1, s_decimal value_2, s_decimal *result) {
  int error = 0;
  for (int i = 0, zaem = 0, res, res_bit; i <= MAX_BIT; i++) {
    res = s_bit_get(value_1, i) - s_bit_get(value_2, i) - zaem;
    zaem = res < 0;
    res_bit = (zaem) ? (-res) % 2 : res % 2;
    s_bit_set(result, i, res_bit);
  }
  s_sign_set(result, s_sign_get(value_1));
  s_scale_set(result, s_scale_get(value_1));
  return error;
}

int s_find_remainder_after_align(s_decimal value, int scale_idx) {
  int remainder = 0;
  for (int i = 0; i < scale_idx; i++) {
    s_decimal tmp;
    remainder = s_remainder_10(value, &tmp);
    value = tmp;
  }
  return remainder;
}

int s_bank_rounding_decimal(s_decimal *value, int remainder) {
  int carry = 0;
  int sign = (remainder < 0) ? -1 : 1;
  remainder = abs(remainder);
  if (remainder > 5 || (remainder == 5 && (value->bits[0] & 1))) {
    carry = sign;
    for (int i = 0, sum; sign == 1 && i <= MAX_BIT && carry != 0; i++) {
      sum = s_bit_get(*value, i) + carry;
      s_bit_set(value, i, sum % 2);
      carry = sum / 2;
    }
    for (int i = 0, sum; sign == -1 && i <= MAX_BIT && carry != 0; i++) {
      sum = s_bit_get(*value, i) + carry;
      s_bit_set(value, i, abs(sum % 2));
      carry = -(sum == -1);
    }
  }
  if (s_is_equal(*value, (s_decimal){{0}})) {
    s_decimal_unify(value);
    value->bits[0] += remainder;
    s_scale_set(value, 1);
  }
  return carry;
}

// UPD 0. decimal -> array[29]. {0, 1, ..}
void s_from_decimal_to_array(s_decimal value, int *array29) {
  s_decimal tmp_1 = {{0}};
  for (int i = 0, remainder; i <= MAX_SCALE; i++) {
    remainder = s_remainder_10(value, &tmp_1);
    array29[i] = remainder;
    value = tmp_1;
  }
}

// UPD 0. array[59] = array_1[29] * array_2[29]. {0, 1, ..}
void s_mul_array(const int *array29_1, const int *array29_2, int *array59_res) {
  for (int i = 0, carry; i <= MAX_SCALE; i++) {
    carry = 0;
    for (int j = 0; j <= MAX_SCALE; j++) {
      int product = array59_res[i + j] + array29_1[i] * array29_2[j] + carry;
      array59_res[i + j] = product % 10;
      carry = product / 10;
    }
    if (carry > 0) {
      array59_res[i + SHORT_ARRAY_LEN] += carry;
    }
  }
}

// UPD 0. array[59] -> decimal. returns errors 0, 1, 2. {.., 1, 0}
int s_array_to_decimal(int *array59, int scale, int sign, s_decimal *result) {
  int error = 0;
  int array29[SHORT_ARRAY_LEN] = {0};
  // array[59] -> array[29], scale 58 -> 28 or (<0)
  s_big_to_small_array(array59, array29, &scale);
  *result = (s_decimal){{0}};
  if (scale < 0) {
    error = (sign) ? 2 : 1;
    *result = s_decimal_inf();
  }
  int highest_digit = 0;
  // найти младшую цифру[index], убрать лидирующие нули, обновить scale
  for (; !error && highest_digit < MAX_SCALE && scale > 0 &&
         array29[highest_digit] == 0;
       highest_digit++, scale--) {
  }

  // перебирает цифры и плюсует умножая на 10 соответствующее разряду число раз
  for (int i = highest_digit;
       !error && (i - highest_digit <= MAX_SCALE && i <= MAX_SCALE); i++) {
    if (array29[i] != 0) {
      s_decimal tmp_result = {{0}};
      s_decimal tmp_1 = {{array29[i]}};
      s_decimal tmp_2;
      for (int j = 1, carry = 0; !error && j <= i - highest_digit; j++) {
        carry = s_multiple_10(tmp_1, &tmp_2);
        if (carry && i - highest_digit == MAX_SCALE) {
          if (scale > 0) {
            scale--;
            tmp_2 = tmp_1;
            int remainder = s_remainder_10(*result, &tmp_1);
            *result = tmp_1;
            s_bank_rounding_decimal(result, remainder);

          } else {
            error = 1;
            *result = s_decimal_inf();
          }
        }
        tmp_1 = tmp_2;
      }
      if (s_add(tmp_1, *result, &tmp_result)) {
        if (scale > 0) {
          scale--;
          int remainder = s_remainder_10(*result, &tmp_2);
          *result = tmp_2;
          s_remainder_10(tmp_1, &tmp_2);
          error = s_add(tmp_2, *result, &tmp_result);
          *result = tmp_result;
          s_bank_rounding_decimal(result, remainder);
        } else {
          error = 1;
          *result = s_decimal_inf();
        }
      }
      // add condition here as well for scale decrease and remainder
      *result = tmp_result;
    }
  }
  if (scale == LONG_ARRAY_LEN) {
    s_decimal tmp;
    s_remainder_10(*result, &tmp);
    *result = tmp;
    scale = MAX_SCALE;
  }
  if (!error) error = s_scale_set(result, scale);
  if (sign) {
    s_sign_set(result, sign);
    if (error == 1) error = 2;
  }
  return error;
}

// UPD 0. array[59] -> array[29] with bank rounding. from low to high digits.
// {0, 1, ..}
static void s_big_to_small_array(int *array59, int *array29, int *scale) {
  for (int i = 0; i <= MAX_SCALE; i++) array29[i] = 0;
  int idx_for_bank_rounding = 0;
  // найти позицию младшей цифры. если она не первая, сделать банковское
  // округление
  int arr_len = s_array_length_from_start(array59, LONG_ARRAY_LEN);
  if (arr_len >= *scale && arr_len > 28) {
    idx_for_bank_rounding = arr_len - 29 + (*scale == arr_len);
  } else if (*scale > 28) {
    idx_for_bank_rounding = *scale - 28;
  }

  if (idx_for_bank_rounding > 0) {
    s_bank_rounding_array(array59, idx_for_bank_rounding);
  }
  int scale_bias = *scale;
  // пробегает массив с конца. уменьшает scale на нули справа
  for (int i = LONG_ARRAY_LEN - 1, j = -1; i >= 0 && j <= MAX_SCALE; i--) {
    // j начинает отсчет, когда встретит первый не 0 или закончится scale--
    // уменьшает scale на количество этих нулей, берет bias для расчета.
    if (j == -1 && (array59[i] != 0 || i <= *scale)) {
      j = 0;
      scale_bias = i - *scale;
    }
    if (j != -1) {
      array29[MAX_SCALE - j] = array59[i];
      j++;
    }
  }
  if (scale_bias >= 0) *scale = MAX_SCALE - scale_bias;
}

// UPD 0. length including leading zeroes from START
static int s_array_length_from_start(const int *array, int array_len) {
  int length = 0;
  for (int i = 1; i <= array_len && length == 0; i++) {
    if (array[array_len - i] != 0) length = array_len - i + 1;
  }
  return length;
}

// UPD 0.
static void s_bank_rounding_array(int *array, int round_idx) {
  int rounding_part_5 = -1;
  // проверяем, равна ли округляемая часть ровно 5
  if (round_idx > 0 && array[round_idx - 1] == 5) {
    rounding_part_5 = 1;
    for (int i = 0; i < round_idx - 1 && rounding_part_5 != 0; i++) {
      if (array[i] != 0) rounding_part_5 = 0;
    }
  }
  if (rounding_part_5 != 1 && round_idx > 0) {
    array[round_idx] += (array[round_idx - 1] >= 5) ? 1 : 0;
  } else {
    int odd = array[round_idx] % 2;
    array[round_idx] += 1 * odd;
  }
}

// UPD 0.
static void s_rotate_array(int *array, int array_length) {
  for (int i = 0, tmp; i < (array_length / 2); i++) {
    tmp = array[i];
    array[i] = array[array_length - i - 1];
    array[array_length - i - 1] = tmp;
  }
}

// UPD 0. returns 1 if first array >=
static int s_arr_is_equal_or_more(const int *array_1, const int *array_2,
                                  int array_len_1, int array_len_2) {
  int res = -1;
  int len_diff = array_len_1 - array_len_2;
  if (len_diff) res = (len_diff > 0) ? 1 : 0;
  for (int i = 0, diff; res == -1 && i < array_len_1; i++) {
    diff = array_1[i] - array_2[i];
    if (diff != 0) res = diff > 0;
    if (i == array_len_1 - 1 && diff == 0) res = 1;
  }
  return res;
}

// UPD 0. returns result of division and array becomes remainder witn new length
// {.., 1, 0}
static int s_array_div_partial(int *array, int *divisor, int *array_len,
                               int divisor_length) {
  int result = 0;
  s_resize_array_with_leading_zeroes(array, array_len);
  // вычитает из делимого делитель, счиатет сколько раз
  while (s_arr_is_equal_or_more(array, divisor, *array_len, divisor_length)) {
    result++;
    for (int i = 1, a, b, zaimstvovanie = 0; i <= *array_len; i++) {
      a = array[*array_len - i];
      b = (i <= divisor_length) ? divisor[divisor_length - i] : 0;
      a -= b + zaimstvovanie;
      if (a < 0) {
        a = 10 + a;
        zaimstvovanie = 1;
      } else
        zaimstvovanie = 0;
      array[*array_len - i] = a;
    }
    s_resize_array_with_leading_zeroes(array, array_len);
  }
  return result;
}

// UPD 0. take away leading zeroes from left fand decrease size {.., 1, 0}
static void s_resize_array_with_leading_zeroes(int *array, int *array_len) {
  int n = 0;
  while (n < *array_len && array[n] == 0) {
    n++;
  }
  for (int i = 0; n > 0 && i < *array_len; i++) {
    array[i] = array[i + n];
  }
  *array_len -= n;
}

// UPD 0.
int s_array_div(int *dividend, int *divisor, int *array_res, int scale_shift) {
  // make arrays from high to low
  int dividend_length = s_array_length_from_start(dividend, LONG_ARRAY_LEN);
  int divisor_length = s_array_length_from_start(divisor, SHORT_ARRAY_LEN);
  s_rotate_array(dividend, dividend_length);
  s_rotate_array(divisor, divisor_length);
  int dividend_int_len = dividend_length + scale_shift;
  int scale = 0;
  int tmp_array[LONG_ARRAY_LEN] = {0};
  int tmp_array_len = 1;
  int *ptr = tmp_array;  // pointer to last figure in tmp_array
  int array_length = 0;
  if (divisor_length == 1 && divisor[0] == 1) {
    for (int i = 0; i < dividend_length; i++) {
      array_res[i] = dividend[i];
      scale += i > dividend_int_len;
      array_length = i + 1;
    }
  } else {
    for (int i = 0; i < LONG_ARRAY_LEN; i++) {
      *ptr++ = dividend[i];
      array_res[i] = s_array_div_partial(tmp_array, divisor, &tmp_array_len,
                                         divisor_length);
      if (array_res[i] >= 0) {
        ptr = tmp_array + tmp_array_len;
      }
      tmp_array_len++;
      array_length = i + 1;
      if (i > dividend_int_len - 1) scale++;
    }
  }
  if (array_length < dividend_int_len) array_length = dividend_int_len;
  s_rotate_array(array_res, array_length);
  if (dividend_int_len > LONG_ARRAY_LEN) {
    scale = -1;
  } else if (dividend_int_len < 0) {
    for (int i = 0; i < LONG_ARRAY_LEN; i++) {
      array_res[i] = (i < LONG_ARRAY_LEN + dividend_int_len)
                         ? array_res[i - dividend_int_len]
                         : 0;
    }
  }
  return scale;
}

/* void s_print_array(const int *array, int len) {
  printf("[ ");
  for (int i = 0; i < len; i++) {
    printf("%d ", array[i]);
  }
  puts("]");
}

void s_decimal_to_string(s_decimal src, char *result) {
  // s_decimal_unify(&src);
  s_decimal d_tmp;
  int sign = s_sign_get(src);
  int scale = s_scale_get(src);
  if (!s_is_inf(src)) {
    s_decimal decimal_to_print = src;
    // make reversed string with remainders /10
    for (int i = 0, pos = 0; i <= MAX_SCALE; i++) {
      char c = s_remainder_10(decimal_to_print, &d_tmp) + 48;
      decimal_to_print = d_tmp;
      result[pos++] = c;
      if (i + 1 == scale) {
        result[pos++] = '.';
      }
    }
    // take away 0 and add sign
    int length = strlen(result) - 1;
    while (length > 0 && result[length] == '0' && result[length - 1] != '.') {
      result[length--] = '\0';
    }
    if (sign) {
      strcat(result, "-");
    }
    // rotate string
    length = (int)strlen(result);
    for (int i = 0; i < length / 2; i++) {
      char c_tmp = result[i];
      result[i] = result[length - i - 1];
      result[length - i - 1] = c_tmp;
    }
  } else {
    if (s_sign_get(src)) strcpy(result, "-");
    strcat(result, "inf");
  }
}

void s_output_decimal(s_decimal src) {
  // s_decimal_unify(&src);
  int sign = s_sign_get(src);
  int scale = s_scale_get(src);
  // print bits
  printf("\t*decimal: '-'=%d, %u %u %u, scale=%u. 3rd bits:", sign, src.bits[2],
         src.bits[1], src.bits[0], scale);
  for (int i = 31; i >= 0; i--) {
    if (i && (i + 1) % 8 == 0) printf(" ");
    printf("%d", (src.bits[3] >> i) & 1);
  }
  puts("");
  // 64 bits int (when not huge mantissa)
  if (s_is_inf(src)) {
    printf("\t*int64_t: ");
    if (sign) printf("-");
    puts("inf");
  } else if (scale == 0) {
    uint64_t check64 = ((uint64_t)src.bits[1] << 32) | src.bits[0];
    printf("\t*int64_t: ");
    if (sign) printf("-");
#ifdef __APPLE__
    printf("%llu\n", check64);
#else
    printf("%lu\n", check64);
#endif
  } else {
    printf("\t*int64_t: it is floating\n");
  }
  // string
  char decimal_string[STRING_LENGTH] = {};
  s_decimal_to_string(src, decimal_string);
  printf("\t*string:  %s\n", decimal_string);
} */
