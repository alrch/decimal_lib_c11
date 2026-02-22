#ifndef HELPERS
#define HELPERS

int s_add_support(s_decimal value_1, s_decimal value_2, s_decimal *result);
int s_sub_support(s_decimal value_1, s_decimal value_2, s_decimal *result);
int s_find_remainder_after_align(s_decimal value, int scale_idx);
int s_bank_rounding_decimal(s_decimal *array, int remainder);
void s_from_decimal_to_array(s_decimal value, int *array29);
void s_mul_array(const int *array59_1, const int *array59_2, int *array59_res);
int s_array_div(int *array_1, int *array_2, int *array_res, int scale_shift);
int s_array_to_decimal(int *array59, int scale, int sign, s_decimal *result);
void s_print_array(const int *array, int len);
void s_decimal_to_string(s_decimal src, char *result);
void s_output_decimal(s_decimal src);
#endif