#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "bcd.h"

#define STACK_SIZE 3


void init_stack(bcd_int_t stack[]);
void push(bcd_int_t value, bcd_int_t stack[]);
bcd_int_t pop(bcd_int_t stack[]);