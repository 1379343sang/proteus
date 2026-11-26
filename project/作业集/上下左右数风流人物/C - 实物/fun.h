void delay(unsigned char i);
void hc_col(unsigned char data1[16][2]);//595Çý¶¯
void hc_row(unsigned char row);


extern unsigned char disp[16][2];
void disp_fun();
void move_left(unsigned char sp);
void move_right(unsigned char sp);
void move_up(unsigned char sp);
void move_dn(unsigned char sp);


extern unsigned char key_val;
void key_fun();

extern unsigned char key_T0;
void init_timer0();


