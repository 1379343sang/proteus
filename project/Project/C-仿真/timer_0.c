#include <REG51.H>
#include "fun.h"
volatile unsigned char ticks;
void init_timer0(void){ TMOD=(TMOD&0xF0)|1; TH0=0xFC; TL0=0x18; ET0=1; EA=1; TR0=1; }
void timer0(void) interrupt 1 {TH0=0xFC; TL0=0x18; ++ticks;}
