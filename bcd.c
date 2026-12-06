/*
 * bcd.c
 *
 * Created: 19/11/2026 22:14:32
 *  Author: Anton
 */ 
#include "bcd.h"

uint8_t is_zero(bcd_int_t *bcd){
	for(uint8_t i = 0; i < NDIGITS; ++i){
		if(bcd->num[i] != 0) return 0;
	}
	return 1;
}

void align(bcd_int_t* LHS, bcd_int_t* RHS){
	
	if(LHS->dot_pos < RHS->dot_pos){
		bcd_shift_right(LHS,RHS->dot_pos-LHS->dot_pos); //right shift LHS dot_pos-LHS->dot_pos times  
	}else{
		bcd_shift_right(RHS,LHS->dot_pos-RHS->dot_pos);
	}
	
}
void bcd_shift_right(bcd_int_t *number, uint8_t n){
	
	for(uint8_t i = 0; i < n ;i++){ //n= antal LSL
		for(uint8_t j = NDIGITS-1 ; j >0 ; --j){
			number->num[j] = number->num[j-1];
		}
		number->num[0] = 0;
		number->dot_pos++;
	}

}
void bcd_shift_left(bcd_int_t *number, uint8_t n){
	
	for(uint8_t i = 0; i < n ;i++){ //n= antal LSL
		for(uint8_t j = 0; j < NDIGITS-1; ++j){
			number->num[j] = number->num[j+1];
		}
		number->num[NDIGITS-1] = 0;
		number->dot_pos--;
	}

}


void logic_normalize(bcd_int_t *value){
	while((value->num[0] == 0) && ( 0 != value->dot_pos)){
		bcd_shift_left(value,1);
	}
}


bcd_int_t get_heltal(bcd_int_t number){
	bcd_int_t out = {0, {0}};
	for(uint8_t i = 0; i <= number.dot_pos; i++){
		out.num[i+NDIGITS-1-number.dot_pos] = number.num[i];
	}
	return out;
}

bcd_int_t get_decimal(bcd_int_t number){
	bcd_int_t out = {0, {0}};
	for(uint8_t i = NDIGITS-1; i > number.dot_pos; i--){
		out.num[i] = number.num[i];
	}
	return out;
}



uint8_t is_lhs_abs_larger(bcd_int_t LHS, bcd_int_t RHS){  //returns 1 if lhs is larger than rhs
	for(uint8_t i = 0; i < NDIGITS; ++i){
		if(LHS.num[i] > RHS.num[i]) return 1;
		if(LHS.num[i] < RHS.num[i]) return 0;
	}
	return 0;
}

bcd_int_t add_abs(bcd_int_t LHS, bcd_int_t RHS){  
	
	bcd_int_t out = {0, {0}, 0, 0};
	uint8_t carry = 0;
	out.dot_pos = LHS.dot_pos;
	
	for(int8_t i = NDIGITS-1; i>=0; --i){
		uint8_t sum = LHS.num[i] + RHS.num[i] + carry;
		if(sum > 9){
			sum -= 10;
			carry = 1;
		}
		else{
			carry = 0;
		}
		out.num[i] = sum;
	}
	if(carry){
		bcd_shift_right(&out,1);
		out.num[0] = carry;
	}

	return out;
}

bcd_int_t sub_abs(bcd_int_t LHS, bcd_int_t RHS){				//LHS >= RHS

	bcd_int_t out = {0, {0}, 0, 0};
	out.dot_pos = LHS.dot_pos;
	
	uint8_t carry = 1;

	for(int8_t i = NDIGITS-1; i >= 0; --i){
		int8_t diff = LHS.num[i] + (9-RHS.num[i])+carry;
		if(diff > 9){
			diff -= 10;
			carry = 1;
		} else{
			carry = 0;
		}
		out.num[i] = diff;
	}

	while(out.num[0] == 0){
		bcd_shift_left(&out,1);
	}
	

	return out;
}


bcd_int_t add(bcd_int_t LHS, bcd_int_t RHS){

	logic_normalize(&LHS);
	align(&RHS,&LHS);
	bcd_int_t out;
		
	if((LHS.negative && !RHS.negative) || (!LHS.negative && RHS.negative)){
		// Olika sign
		if(1 == is_lhs_abs_larger(LHS,RHS)){
			out = sub_abs(LHS,RHS);             //störst belopp
			out.negative = LHS.negative;
		}else{
			out = sub_abs(RHS, LHS);
			out.negative = RHS.negative;
		}
		
	} else if(!LHS.negative && !RHS.negative){
		out = add_abs(LHS,RHS);
		out.negative = 0;
	}
	else{
		out = add_abs(LHS, RHS);
		out.negative = 1;
	}
	if(is_zero(&out)) out.negative = 0;
	out.dot_placed=1;
	return out;
}


 // a - b =c ;    a= minuend b=subtrahand c=diff
bcd_int_t logic_sub(bcd_int_t minuend , bcd_int_t subtrahend ){ 
	
	logic_normalize(&subtrahend);
	align(&minuend, &subtrahend);
	
	bcd_int_t out = {0, {0}};
	if((!subtrahend.negative && minuend.negative)){		// (-a) - b  = -(a+b)
			out = add_abs(subtrahend, minuend);	
			out.negative = 1;
	}else if(subtrahend.negative && !minuend.negative){    // a - (-b) = + (a + b)    CHECK
		out = add_abs(subtrahend, minuend);
		out.negative = 0;
	} else if(!subtrahend.negative && !minuend.negative){  // a - (b) = +/- c 
		if(1 == is_lhs_abs_larger(minuend,subtrahend)){			//b>a
			out = sub_abs(minuend,subtrahend);            	
			out.negative = 0;
		}else{																						
			out = sub_abs(subtrahend,minuend);
			out.negative = 1;							
		}
	}else{													//(-a) - (-b)	
		if(1 == is_lhs_abs_larger(minuend,subtrahend)){    
			out = sub_abs(minuend,subtrahend);             //störst belopp
			out.negative = 1;
		}else{
			out = sub_abs(subtrahend, minuend);
			out.negative = 0;	
		}
	}
	if(is_zero(&out)) out.negative = 0;	
	out.dot_placed = 1;
	return out;
}
