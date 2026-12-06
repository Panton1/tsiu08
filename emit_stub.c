// 

#include "emit.h"

// emulated screen in memory:
// 4 rows with 16 visible characters
char display[4][17];

void emit_init(void){
	// Write EOL to first element in all rows
	for(uint8_t i = 0; i < 4; ++i){
		display[i][0] = '\0';
	}
}

void emit_line(uint8_t row, const uint8_t *s){
	uint8_t i = 0;
	while(s[i] && i < 16){
		display[row][i] = s[i];
		++i;
	}
	while(i < 16){
		display[row][i] = ' ';
		++i;
	}
	display[row][16] = '\0';
}