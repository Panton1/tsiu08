/*
 * Sprint1.c
 *
 * Created: 2026-11-12 19:21:47
 * Author : jonte
 */ 
#define F_CPU 16000000UL

#include <avr/sleep.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdbool.h>
#include <avr/cpufunc.h>
#include <util/delay.h>
#include "key_stub.h"
#include "emit.h"
#include "bcd.h"
#include "stacks.h"


// Constant definitions
enum{ EV_KEY = 0, NUM_EVENTS };

#define LINE_LEN 16
static const uint8_t ASCII = '0';
#define DD_MOSI PB5
#define DD_SCK PB7
#define DD_SS PB4
#define SPEAKER PA0
#define SLA_R 0x20
#define ERROR 0xFF

//New declarations
volatile uint16_t timer_tick = 0;	// Timer
volatile bool twi_flag = false;		// TWI
uint8_t twi_data = 0xFF;
const uint8_t ascii_lookup[10] = {'+', '-', '*', '/', 'E', 'C', 'S', ',', 0x01, 0x02};

// Globala variabler
uint8_t display_data;				// Display
bool display_update = false;

// Variable declarations
static volatile uint16_t timer0_flag;
static uint8_t events;
static uint8_t key_code;

static uint8_t entered[4][LINE_LEN+1];
static bool display_dirty;

static bcd_int_t current_num = {0, {0}, 0, 0};
static uint8_t cursor = 0;



bcd_int_t undo_stack[STACK_SIZE];
bcd_int_t number_stack[STACK_SIZE];
uint8_t undo_counter = STACK_SIZE;

// Funktioner som används i hal()
void SPI_init(void);
void timer_init(void);
void timer_delay(uint16_t delay);
void twi_init(void);
void display_init_seq(void);
void display_init(uint8_t data);

void hal(void)
{
	SPI_init();
	timer_init();
	twi_init();

	DDRC |= (1 << PINC6);
	DDRA |= (1 << SPEAKER);  // Högtalare på PA0

	sei();
	
	display_init_seq();
}

ISR(TIMER0_COMPA_vect)
{
	timer_tick++;
	
	static uint8_t twi_tick = 0;
	static uint8_t twi_tick_2 = 0;
	twi_tick++;
	
	if (twi_tick >= 100)
	{
		twi_tick_2++;
		twi_tick = 0;
		twi_flag = true;
	}
	if (twi_tick_2 >= 100)
	{
		PORTC ^= (1 << PINC6);  // Busy light blink
		twi_tick_2 = 0;
	}
}

void timer_delay(uint16_t delay)
{
	timer_tick = 0;

	while (timer_tick < delay);
}

void SPI_init(void)
{
	/* Set MOSI and SCK output, all others input */
	DDRB = (1 << DD_MOSI) | (1 << DD_SCK) | (1 << DD_SS);
	/* Enable SPI, Master, set clock rate fck/16 */
	SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR1) | (1 << SPR0);

	// SPSR &= ~(1 << SPI2X); // stänger av dubbel hastighet, denna ska inte behövas

	PORTB |= (1 << DD_SS); // Sätt RS hög
}

void timer_init(void)
{
	TCCR0A = (1 << WGM01);   // CTC mode
	TCCR0B = (1 << CS01);    // Prescaler = 8, alltså 2MHz vilket blir 0,5 us
	OCR0A = 199;             // Från 0 - 199, alltså 200. 200 * 0,5 = 100 us
	TIMSK0 |= (1 << OCIE0A); // Avbrott
}

void twi_init(void)
{
	TWSR = 0x00;  // Prescaler = 1
	TWBR = 72;    // 100 kHz vid 16 MHz  Detta för att matcha 328:an
	TWCR = (1<<TWEN);
}


void display_init_seq(void)
{
	// Alla delays är tagna från databladet för ST9720 (8-bitar interface)
	timer_delay(500);	// Vänta 50 ms för att Vdd ska bli stabil
	display_init(0x30); // function set
	timer_delay(10);
	
	display_init(0x30); // function set igen
	timer_delay(10);	// denna kanske måste ökas (ska vara > 100us)
	
	display_init(0x08); // Display OFF
	timer_delay(2);
	display_init(0x01); // Display Clear
	timer_delay(2);
	
	display_init(0x06); // Entry mode
	timer_delay(2);
	
	display_init(0x0C); // Display ON
	timer_delay(2);

	display_init(0x80);
	timer_delay(2);
}

void SPI_MasterTransmit(unsigned char data)
{
	/* Start transmission */
	SPDR = data;
	/* Wait for transmission complete */
	while(!(SPSR & (1<<SPIF)));
}


void display_init(uint8_t data)
{
	SPI_MasterTransmit(0xF8);
	SPI_MasterTransmit(data & 0xF0);		// high nibble
	SPI_MasterTransmit((data << 4) & 0xF0); // low nibble

	timer_delay(2);
}

void display_ascii(uint8_t data)
{
	SPI_MasterTransmit(0xFA);
	SPI_MasterTransmit(data & 0xF0);		// high nibble
	SPI_MasterTransmit((data << 4) & 0xF0); // low nibble

	timer_delay(2);
}


void start_animation(void)
{
	const char start_text[] = "CALC IS SHORT   FOR CALCULATOR ";

	for (uint8_t i = 0; start_text[i] != '\0'; i++)
	{
		display_ascii(start_text[i]);
		timer_delay(1000);
	}
	display_ascii(0x02);
	timer_delay(500);
}

uint8_t twi_byte(void)
{
	TWCR = (1<<TWINT)|(1<<TWSTA)|(1<<TWEN);	// Start
	
	while (!(TWCR & (1<<TWINT)));

	TWDR = (SLA_R << 1) | 1;				// Skickar slavadress & läsbit
	TWCR = (1<<TWINT) | (1<<TWEN);
	
	while (!(TWCR & (1<<TWINT)));
	
	TWCR = (1<<TWINT) | (1<<TWEN);			// Tar emot en byte
	
	while (!(TWCR & (1<<TWINT)));
	
	uint8_t data = TWDR;					// Sparar data
	
	TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWSTO);	// STOP
	
	return data;
}

bool parity_bit_check(uint8_t data)	// Denna kollar om paritetsbiten stämmer med antalet ettor i byten
{
	unsigned count = 0;
	
	for (uint8_t i = 0; i < 7; i++)
	{
		count += (data >> i) & 1;
	}
	
	return ((count % 2 == 0) && ((data & 0x80) == 0x80)) ||
	((count % 2 == 1) && ((data & 0x80) == 0x00));
}

uint8_t translate_twi(uint8_t data)
{
	if (parity_bit_check(data))
	{
		switch (data & 0x30) // kollar bit 4 f¨or 0:a eller 1:a f¨or siffra resp. operator
		{
			case 0x00: // Siffror 0- 9
			if ((data & 0x0F) <=9)
			{
				return '0' + (data & 0x0F);
			}
			break;
			case 0x10: // Operatorer, Decimal, Clear, Enter, Second (2nd), 2 st "oanv¨anda" (smileys och h¨ogtalare)
			if ((data & 0x0F) <= 9)
			{
				if ((data & 0x0F) == 9) // Ifylld smiley
				{
					morse_raka();
				}
				else
				{
					return ascii_lookup[data & 0x0F];
				}
			}
			break;
		}
	}
	else
	{
		return ERROR;
	}
	return ERROR;
}


// ========== Översätter ASCII-kod från KEY() till BCD_INT_t ========== 
static void parse(void){
	
	// If user pressed KEY_DOT, the dot index should follow
	// the shifts in future parse() calls.
	// Ignores multiple dot parses.
	// Ignore if current_num.num is full
	if(key_code == KEY_DOT && !current_num.dot_placed){
		current_num.dot_placed = 1;
		if((current_num.num[0] == 0) && cursor == 0){
			cursor++;
		}
	} else if(key_code != KEY_DOT){
	/*	
		// Make space for the new number by
		// Shifting current_num to the left.
		for(uint8_t i = 0; i < NDIGITS - 1; ++i){
			current_num.num[i] = current_num.num[i+1];
		}
		*/
		// Insert the new number on the rightmost index in current_num.
		if(cursor < NDIGITS){
			if(!current_num.dot_placed) current_num.dot_pos = cursor;
			current_num.num[cursor++] = key_code-ASCII;
		}
		
		
	}
}

// ========== Translate a BCD_INT_t to ASCII-code, formatted ========== 
static void format(bcd_int_t bcd, uint8_t asc[LINE_LEN+1]){
	
	asc[0] = (bcd.negative) ? '-' : ' ';
	
	bool dot_written = 0;
	
	for(uint8_t i = 0; i < NDIGITS; ++i){
		
		asc[i+1+dot_written] = bcd.num[i]+ASCII;
		if(i == bcd.dot_pos){
			dot_written = 1;
			asc[i+1+dot_written] = '.';
			
		}
		
	}

	
	
	// if NDIGITS < LINE_LEN then
	// fill leftmost non-numbers with blank spaces
	
	/*
	for(uint8_t i = 0; i < LINE_LEN-NDIGITS-2; ++i){
		asc[i] = ' ';
	}
	
	for(uint8_t i = 0; i < NDIGITS; ++i){
		
		// Write content of bcd.num to buffer, right-adjusted
		int8_t index = (LINE_LEN-NDIGITS-1-dot_not_written)+i;
		if(index < 0) index = 0;
		asc[index] = bcd.num[i]+ASCII;
		
		if(i == bcd.dot_pos){
			// Write the dot, and increment the index for the rest
			// of bcd to be written into buffer
			dot_not_written = 0;
			asc[index+1] = '.';
		}
	}*/
	
	// Write the sign of bcd on the rightmost visible index in the buffer
	// Write EOL sign (\0) at the end of buffer (invisible character)
	asc[LINE_LEN] = '\0';
}

// ========== Push current_num on the stack ==========
static void save(void){
	push(current_num, number_stack);

	// Re initiate current_num to canon 0 after saving
	current_num.negative = 0;
	current_num.dot_pos = 0;
	current_num.dot_placed = 0;
	cursor = 0;
	
	for(uint8_t i = 0; i < NDIGITS; ++i){
		current_num.num[i] = 0;
	}
}

static void update_screen(void){
	// Format number_stack and to presentable format and write to buffer
	for(uint8_t i = 1; i <= 3; ++i){
		format(number_stack[i-1], entered[i]);
	}
	// Same as for current num, to make echo possible
	format(current_num, entered[0]);
	
	// Send buffer to display to be displayed
	for(uint8_t i = 0; i < 4; ++i){
		emit_line(i, entered[i]);
	}
}


static void undo(void){
	if(undo_counter < STACK_SIZE){
		
		current_num = pop(undo_stack);
		undo_counter++;
	}
	
}

// ========== key_code interpreter ========== 
static void on_key(void){
	// decode what key had been pressed
	// Act accordingly to the key in question
	
	if((key_code >= '0' && key_code <= '9') || key_code == KEY_DOT){
		
		push(current_num, undo_stack);
		if(undo_counter > 0) undo_counter--;
		parse();
		
	} else switch(key_code){
		
		case KEY_ENTER:
			save();
			init_stack(undo_stack);
			break;
		case KEY_CHS:	current_num.negative = !current_num.negative;				break;
		case KEY_PLUS:	current_num = add(current_num, pop(number_stack));			break;
		case KEY_SUB:	current_num = logic_sub(pop(number_stack), current_num);	break;
		case KEY_UNDO:	undo();														break;
	}
	display_dirty = 1;
}

// ===== Event interpreter =====
static void event_caller(uint8_t e){
	switch(e){
		case EV_KEY:
			on_key();
			break;
		default:
			break;
	}
}

static void logic(void){
	
	// For all possible events, i:
	// Call event_caller(i) with appropriate event and consume the event
	for(uint8_t i = 0; i < NUM_EVENTS; ++i){
		if(events & (1<<i)){
			events &= ~(1<<i);
			event_caller(i);
		}
	}
	
	// call update_screen() if the buffer is updated
	if(!display_dirty) return;
	display_dirty = 0;
	update_screen();
}


static void housekeeping(void){
	if(!twi_flag) return;
	twi_flag = 0;
	twi_data = twi_byte();
	// Get new key_code from key_stub.c
	// Generate EV_KEY if other than KEY_NONE
	
	uint8_t k = key_poll();
	if(k != KEY_NONE){
		key_code = k;
		events |= (1<<EV_KEY);
	}
}


static void init(void){
	//Initiate stacks
	init_stack(number_stack);
	init_stack(undo_stack);

}

int main(void)
{
	init();	
	hal();

    display_init(0x01);
    timer_delay(300);

    start_animation();

    display_init(0x01);
    timer_delay(2);
	set_sleep_mode(SLEEP_MODE_IDLE);
    while (1) 
    {
 		housekeeping();
 		logic();
	sleep_enable();
	sleep_cpu();
	sleep_disable();
    }
}