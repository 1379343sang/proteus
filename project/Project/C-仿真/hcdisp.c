#include <REG51.H>
#include "fun.h"
#include "font16.h"
unsigned char idata disp[16][2];
/* Group boundaries are in 8-column tiles. */
static unsigned char code boundary[]={0,15,33,49};
void render(unsigned char group,unsigned char pos)
{
    unsigned char a,b,c,y,k=pos&7,first=boundary[group],end=boundary[group+1];
    a=first+(pos>>3); b=a+1; if(b==end)b=first;
    c=b+1; if(c==end)c=first;
    for(y=0;y<16;y++) {
        unsigned char x0=tiles[a][y],x1=tiles[b][y],x2=tiles[c][y];
        if(k) {
            disp[y][0]=(unsigned char)((x0<<k)|(x1>>(8-k)));
            disp[y][1]=(unsigned char)((x1<<k)|(x2>>(8-k)));
        } else { disp[y][0]=x0; disp[y][1]=x1; }
    }
}
