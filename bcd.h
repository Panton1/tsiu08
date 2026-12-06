/*
 * bcd.h
 *
 * Created: 19/11/2026 22:02:38
 *  Author: Anton
 */

#ifndef BCD_H_
#define BCD_H_
#define NDIGITS 6

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
	bool negative;
	uint8_t num[NDIGITS];
	uint8_t dot_pos;
	bool dot_placed;
} bcd_int_t;

uint8_t is_zero(bcd_int_t *bcd);
void align(bcd_int_t *LHS, bcd_int_t *RHS);
void bcd_shift_left(bcd_int_t *number, uint8_t n);
void bcd_shift_right(bcd_int_t *number, uint8_t n);

void logic_normalize(bcd_int_t *value);


uint8_t is_lhs_abs_larger(bcd_int_t LHS, bcd_int_t RHS);

bcd_int_t add_abs(bcd_int_t LHS, bcd_int_t RHS);

bcd_int_t sub_abs(bcd_int_t LHS, bcd_int_t RHS);

bcd_int_t add(bcd_int_t LHS, bcd_int_t RHS);

bcd_int_t logic_sub(bcd_int_t minuend, bcd_int_t subtrahend);

#endif /* BCD_H_ */