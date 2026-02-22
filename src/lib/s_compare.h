#ifndef COMPARE
#define COMPARE

int s_zero_check_and_transform(s_decimal *src);
int s_is_equal(s_decimal value_1, s_decimal value_2);
int s_is_not_equal(s_decimal value_1, s_decimal value_2);
int s_is_less(s_decimal value_1, s_decimal value_2);
int s_is_less_or_equal(s_decimal value_1, s_decimal value_2);
int s_is_greater(s_decimal value_1, s_decimal value_2);
int s_is_greater_or_equal(s_decimal value_1, s_decimal value_2);
#endif