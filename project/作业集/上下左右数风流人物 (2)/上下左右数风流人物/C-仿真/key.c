#include <REG51.H>
#include "fun.h"
sbit reverse_key=P3^4;
sbit group_key=P3^7;
static volatile unsigned char serial_events;
/* Sample every 10 ms; three equal samples confirm press or release. */
unsigned char read_keys(void){
    static unsigned char h1,h2,held;
    unsigned char events;
    ES=0; events=serial_events; serial_events=0; ES=1;
    h1=((h1<<1)|(!reverse_key))&7;
    h2=((h2<<1)|(!group_key))&7;
    if(h1==0) held &= ~1;
    if(h2==0) held &= ~2;
    if(h1==7 && !(held&1)){held|=1;events|=1;}
    if(h2==7 && !(held&2)){held|=2;events|=2;}
    return events;
}
/* Preserve the existing serial controls: 1 reverses, 4 changes group. */
void init_uart(void){PCON&=0x7F;TMOD=(TMOD&0x0F)|0x20;TH1=TL1=0xF3;SCON=0x50;TR1=1;ES=1;EA=1;}
void uart(void) interrupt 4 {
    unsigned char v;
    if(RI){v=SBUF;RI=0;if(v==1||v=='1')serial_events|=1;else if(v==4||v=='4')serial_events|=2;}
    if(TI)TI=0;
}
