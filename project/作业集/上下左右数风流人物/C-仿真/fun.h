void delay(unsigned char i);
void hc_col(unsigned char idata data1[16][2]);//595Çý¶¯
void hc_row(unsigned char row);

//extern unsigned char temp[16],step,cnt,row,col,speed;
extern unsigned char idata disp[16][2];
void disp_fun();
void move_left(unsigned char sp);
void move_right(unsigned char sp);
void reset_scroll_temp(unsigned char dir);
void init_chinese_window();
void str_cpy(unsigned char change);
void clear_disp();
void show_time(unsigned char hour,unsigned char min,unsigned char dir);
void reset_time_window();

extern unsigned char key_val;
void key_fun();
void init_uart();

extern unsigned char idata key_T0;
extern unsigned char idata sec_flag;
void init_timer0();














