#include<reg51.h>
#include"fun.h"
sbit hc_A=P0^0;
sbit hc_B=P0^1;
sbit hc_C=P0^2;
sbit E1=P0^3;
void hc_row(unsigned char row)
{
	switch(row)
	{
		case 0:hc_A=0;hc_B=0;hc_C=0;E1=1;break;
	    case 1:hc_A=1;hc_B=0;hc_C=0;E1=1;break;
		case 2:hc_A=0;hc_B=1;hc_C=0;E1=1;break;
		case 3:hc_A=1;hc_B=1;hc_C=0;E1=1;break;
		case 4:hc_A=0;hc_B=0;hc_C=1;E1=1;break;
		case 5:hc_A=1;hc_B=0;hc_C=1;E1=1;break;
		case 6:hc_A=0;hc_B=1;hc_C=1;E1=1;break;
		case 7:hc_A=1;hc_B=1;hc_C=1;E1=1;break;
		case 100:E1=0;break;
	}
}