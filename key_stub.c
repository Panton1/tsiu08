#include "key_stub.h"

static const char script[] = "999999E11111+";
static const uint16_t d = 5;
static uint8_t pos;
static uint8_t ticks;

uint8_t key_poll(void){
	
	// Simulate a key press every d ms
	if(++ticks < d) return KEY_NONE;
	ticks = 0;
	
	char c = script[pos];
	if (c == '\0') return KEY_NONE;
	++pos;
	switch(c){
		case 'E': return KEY_ENTER; break;
		case 'C': return KEY_CHS;	break;
		case '+': return KEY_PLUS;	break;
		case '-': return KEY_SUB;	break;
		case '.': return KEY_DOT;	break;
		case 'Z': return KEY_UNDO;	break;
		default: return (uint8_t)c; break;
	}
	
}