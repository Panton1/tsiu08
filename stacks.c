#include "stacks.h"



void init_stack(bcd_int_t stack[]){
	
	// Set all elements in stack to canon 0
	for(uint8_t i = 0; i < STACK_SIZE; ++i){
		stack[i] = (bcd_int_t){0, {0}, 0, 0};
	}
}




void push(bcd_int_t value, bcd_int_t stack[]){
	// Guarantee a pushed 0 to be canon
	if(is_zero(&value)){
		value.negative = 0;
		value.dot_pos = 0;
	}
	
	// Make place for a new bcd_int_t in stack
	// by moving all elements up.
	for(uint8_t i = STACK_SIZE-1; i >= 1; --i){
		stack[i] = stack[i-1];
	}
	
	// Insert the new bcd_int_t to the stack
	logic_normalize(&value);
	stack[0] = value;
	
}

bcd_int_t pop(bcd_int_t stack[]){
	
	// save the first element in stack to be returned
	bcd_int_t result = stack[0];
	
	// Move all other elements down and write a canon 0 on the top
	for(uint8_t i = 0; i < STACK_SIZE-1;i++){
		stack[i] = stack[i+1];
	}
	stack[STACK_SIZE-1] = (bcd_int_t){0,{0}, 0};
	return result;
}