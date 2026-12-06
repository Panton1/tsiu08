#pragma once
#include <stdint.h>
#define KEY_NONE 0
#define KEY_ENTER 0x0D
#define KEY_CHS 0x0E
#define KEY_PLUS 0X10
#define KEY_SUB 0X2D
#define KEY_DOT 0x2E
#define KEY_UNDO 0x11


uint8_t key_poll(void);