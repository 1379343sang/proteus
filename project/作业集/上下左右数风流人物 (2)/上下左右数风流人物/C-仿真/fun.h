#ifndef FUN_H
#define FUN_H
void hc_col(unsigned char idata frame[16][2]);
void hc_row(unsigned char row);
void init_timer0(void);
extern volatile unsigned char ticks;
void init_uart(void);
unsigned char read_keys(void);
void render(unsigned char group,unsigned char pos);
extern unsigned char idata disp[16][2];
#endif
