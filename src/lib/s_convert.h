#ifndef CONVERT
#define CONVERT

int s_from_int_to_decimal(int src, s_decimal *dst);
int s_from_decimal_to_int(s_decimal src, int *dst);
int s_from_float_to_decimal(float src, s_decimal *dst);
int s_from_decimal_to_float(s_decimal src, float *dst);

#endif