#include "fun.h"
static unsigned char code widths[]={120,144,128};
void main(void){
    unsigned char group=0,pos=0,right=0,last_key=0,last_move=0,now,ev;
    hc_row(100); render(group,pos); init_timer0(); init_uart();
    for(;;){
        hc_col(disp);
        now=ticks;
        if((unsigned char)(now-last_key)>=10){
            last_key=now; ev=read_keys();
            if(ev&1)right^=1;
            if(ev&2){ if(++group==3)group=0;pos=0;render(group,pos);last_move=now; }
        }
        if((unsigned char)(now-last_move)>=72){
            last_move+=72;
            if(right){if(pos==0)pos=widths[group];--pos;}
            else if(++pos==widths[group])pos=0;
            render(group,pos);
        }
    }
}
