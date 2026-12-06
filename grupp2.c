#include "grupp2.h"




void timer_delay(uint16_t delay)
{
	timer_tick = 0;

	while (timer_tick < delay);
}