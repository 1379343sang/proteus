#include <reg52.h>
#include <intrins.h>

typedef unsigned char uchar;
typedef unsigned int  uint;

#define UP_ROW    P0    // Y0~Y7 (P0.0=Y7, P0.7=Y0)
#define DOWN_ROW  P2    // Y8~Y15 (P2.0=Y15, P2.7=Y8)

sbit S2_TextTime    = P3^2;
sbit S6_AdjustM     = P3^3;
sbit S3_AdjustH     = P3^4;
sbit S5_ScrollDir   = P3^5;

uchar hour = 12, min = 0, sec = 0;
uchar time_cnt = 0;

bit run_time   = 1;
bit disp_text  = 1;
bit scroll_reverse = 0;

uchar net = 0;
uchar k   = 0;
uchar startline1 = 0, endline1 = 7;
uchar startline2 = 8, endline2 = 15;

bit uart_rec_flag = 0;
uchar uart_buf[16];

#define len_of_hanzi 4
#define len_of_num   12
#define len_of_msg   7


// 16*16????
uchar code HANZI[4][32] = {
{0x20,0x00,0x27,0xFF,0x24,0x00,0x24,0x10,
0x26,0x90,0x25,0x90,0x24,0x90,0xFC,0xFE,
0x24,0x90,0x25,0x90,0x26,0x90,0x24,0x12,
0x24,0x01,0x27,0xFE,0x20,0x00,0x00,0x00},

{0x00,0x00,0x00,0x00,0x00,0xFF,0xFE,0x92,
0x92,0x92,0x92,0x92,0x92,0x92,0x92,0x92,
0x92,0x92,0x92,0x92,0x92,0x92,0xFE,0x92,
0x00,0xFF,0x00,0x00,0x00,0x00,0x00,0x00},

{0x01,0x01,0x3F,0xFE,0x69,0x40,0xA7,0x32,
0x21,0x01,0x3F,0xFE,0x00,0x01,0x10,0x06,
0x13,0xF8,0x92,0x00,0x52,0x00,0x13,0xFC,
0x10,0x02,0x10,0x02,0x00,0x1E,0x00,0x00},

{0x08,0x00,0x30,0x02,0x22,0x02,0x24,0x82,
0x28,0x82,0x20,0x82,0xA0,0x82,0x60,0xFE,
0x20,0x82,0x20,0x82,0x28,0x82,0x24,0x82,
0x22,0x02,0x28,0x02,0x30,0x00,0x00,0x00}
};



// 0~9 16*8????
uchar code SHUZI[12][16] =
{
{0x00,0x00,0x07,0xF0,0x08,0x08,0x10,0x04,0x10,0x04,0x08,0x08,0x07,0xF0,0x00,0x00},/*"0",0*/
{0x00,0x00,0x00,0x00,0x08,0x04,0x08,0x04,0x1F,0xFC,0x00,0x04,0x00,0x04,0x00,0x00},/*"1",1*/
{0x00,0x00,0x0E,0x0C,0x10,0x14,0x10,0x24,0x10,0x44,0x10,0x84,0x0F,0x0C,0x00,0x00},/*"2",2*/
{0x00,0x00,0x0C,0x18,0x10,0x04,0x10,0x84,0x10,0x84,0x11,0x44,0x0E,0x38,0x00,0x00},/*"3",3*/
{0x00,0x00,0x00,0x60,0x01,0xA0,0x02,0x24,0x0C,0x24,0x1F,0xFC,0x00,0x24,0x00,0x24},/*"4",4*/
{0x00,0x00,0x1F,0x98,0x11,0x04,0x11,0x04,0x11,0x04,0x10,0x88,0x10,0x70,0x00,0x00},/*"5",5*/
{0x00,0x00,0x07,0xF0,0x08,0x88,0x11,0x04,0x11,0x04,0x09,0x04,0x00,0xF8,0x00,0x00},/*"6",6*/
{0x00,0x00,0x18,0x00,0x10,0x00,0x10,0x7C,0x11,0x80,0x16,0x00,0x18,0x00,0x00,0x00},/*"7",7*/
{0x00,0x00,0x0E,0x38,0x11,0x44,0x10,0x84,0x10,0x84,0x11,0x44,0x0E,0x38,0x00,0x00},/*"8",8*/
{0x00,0x00,0x0F,0x80,0x10,0x48,0x10,0x44,0x10,0x44,0x08,0x88,0x07,0xF0,0x00,0x00},/*"9",9*/
{0x00,0x00,0x00,0x00,0x00,0x6C,0x00,0x6C,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},//£º
{0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},//¿Õ°×
};

uchar NUM_MSG[7] = {2, 2, 10, 0, 2, 11, 11};



void delay(uchar t)
{
    uint i,j;
    for(i = t; i > 0; i--)
        for(j = 110; j > 0; j--);
}

void delay_ms(uint t)
{
    uint i,j;
    for(i = t; i > 0; i--)
        for(j = 110; j > 0; j--);
}

// ????????(?????????,??????)
uchar ReverseByte(uchar dat)
{
    uchar i, res = 0;
    for(i=0; i<8; i++)
    {
        res <<= 1;
        res |= dat & 0x01;
        dat >>= 1;
    }
    return res;
}

void displayHANZI(){ 
    uchar i, aa;
    uchar tempUp, tempDown;
    uint pos1, pos2;
    uchar idx, off;

    for(i = 0; i <= 15; i++) 
    {
        // 1. ??????????:????
        P1 = i; 

        // ??????????:j??????i,net????
        pos1 = 2 * (i + net) % (len_of_hanzi * 32);
        idx = pos1 / 32;
        off = pos1 % 32;
        tempUp = HANZI[idx][off];

        pos2 = (2 * (i + net) + 1) % (len_of_hanzi * 32);
        idx = pos2 / 32;
        off = pos2 % 32;
        tempDown = HANZI[idx][off];

        // 2. ??????P0/P2??+???,???????????
        UP_ROW = ReverseByte( ReverseByte(tempUp) );
        DOWN_ROW = ReverseByte( ReverseByte(tempDown) );

        delay(2);

        // ??,?????????
        UP_ROW = 0;
        DOWN_ROW = 0;
        P1 = 0x00;
    }
}

// ??????????P1??,??????
void display_number_left(uchar* numbers, uchar len)
{
    uchar j, i;
    uchar tempUp, tempDown, resDown;
    uchar line;
    uchar num;

    if(endline1 < startline1 || endline1 == 7)
    {
        for(j = 0; j <= endline1; j++)
        {
            P1 = j; // ???
            line = (j + k) % 4;
            num  = numbers[k % len];

            tempDown = SHUZI[num][line * 4];
            tempUp   = SHUZI[num][line * 4 + 2];

            UP_ROW = ReverseByte(tempUp);

            resDown = 0;
            for(i = 0; i < 8; i++){
                resDown = (resDown << 1) | (tempDown & 1);
                tempDown >>= 1;
            }
            DOWN_ROW = ReverseByte(resDown);

            delay(2);
            UP_ROW = 0;
            DOWN_ROW = 0;
            P1 = 0x00;
        }

        for(j = startline2; j <= endline2; j++)
        {
            P1 = j; // ???
            line = (j + k) % 4;
            num  = numbers[(k + 1) % len];

            tempDown = SHUZI[num][line * 4];
            tempUp   = SHUZI[num][line * 4 + 2];

            UP_ROW = ReverseByte(tempUp);

            resDown = 0;
            for(i = 0; i < 8; i++){
                resDown = (resDown << 1) | (tempDown & 1);
                tempDown >>= 1;
            }
            DOWN_ROW = ReverseByte(resDown);

            delay(2);
            UP_ROW = 0;
            DOWN_ROW = 0;
            P1 = 0x00;
        }

        if(startline1 != 0)
        {
            for(j = startline1; j < 16; j++)
            {
                P1 = j; // ???
                line = (j + k) % 4;
                num  = numbers[(k + 2) % len];

                tempDown = SHUZI[num][line * 4];
                tempUp   = SHUZI[num][line * 4 + 2];

                UP_ROW = ReverseByte(tempUp);

                resDown = 0;
                for(i = 0; i < 8; i++){
                    resDown = (resDown << 1) | (tempDown & 1);
                    tempDown >>= 1;
                }
                DOWN_ROW = ReverseByte(resDown);

                delay(2);
                UP_ROW = 0;
                DOWN_ROW = 0;
                P1 = 0x00;
            }
        }
    }

    if(endline2 != 15)
    {
        for(j = 0; j <= endline2; j++)
        {
            P1 = j; // ???
            line = (j + k) % 4;
            num  = numbers[(k - 1 + len) % len];

            tempDown = SHUZI[num][line * 4];
            tempUp   = SHUZI[num][line * 4 + 2];

            UP_ROW = ReverseByte(tempUp);

            resDown = 0;
            for(i = 0; i < 8; i++){
                resDown = (resDown << 1) | (tempDown & 1);
                tempDown >>= 1;
            }
            DOWN_ROW = ReverseByte(resDown);

            delay(2);
            UP_ROW = 0;
            DOWN_ROW = 0;
            P1 = 0x00;
        }

        for(j = startline1; j <= endline1; j++)
        {
            P1 = j; // ???
            line = (j + k) % 4;
            num  = numbers[(k + len) % len];

            tempDown = SHUZI[num][line * 4];
            tempUp   = SHUZI[num][line * 4 + 2];

            UP_ROW = ReverseByte(tempUp);

            resDown = 0;
            for(i = 0; i < 8; i++){
                resDown = (resDown << 1) | (tempDown & 1);
                tempDown >>= 1;
            }
            DOWN_ROW = ReverseByte(resDown);

            delay(2);
            UP_ROW = 0;
            DOWN_ROW = 0;
            P1 = 0x00;
        }

        for(j = startline2; j < 16; j++)
        {
            P1 = j; // ???
            line = (j + k) % 4;
            num  = numbers[(k + 1) % len];

            tempDown = SHUZI[num][line * 4];
            tempUp   = SHUZI[num][line * 4 + 2];

            UP_ROW = ReverseByte(tempUp);

            resDown = 0;
            for(i = 0; i < 8; i++){
                resDown = (resDown << 1) | (tempDown & 1);
                tempDown >>= 1;
            }
            DOWN_ROW = ReverseByte(resDown);

            delay(2);
            UP_ROW = 0;
            DOWN_ROW = 0;
            P1 = 0x00;
        }
    }
}

void Update_Num_Msg(void)
{
    NUM_MSG[0] = hour / 10;
    NUM_MSG[1] = hour % 10;
    NUM_MSG[2] = 10;
    NUM_MSG[3] = min / 10;
    NUM_MSG[4] = min % 10;
    NUM_MSG[5] = 11;
    NUM_MSG[6] = 11;
}
void displayNumScroll(void)
{
    uchar i;
    uint pos;
    uchar num, off;

    for(i = 0; i < 16; i++)
    {
        pos = (i + k) % (len_of_msg * 8);
        num = NUM_MSG[pos / 8];
        off = (pos % 8) * 2;

        P1 = i;
        UP_ROW = SHUZI[num][off];
        DOWN_ROW = SHUZI[num][off + 1];
        delay(2);
        UP_ROW = 0;
        DOWN_ROW = 0;
        P1 = 0x00;
    }
}
void Timer0_Init(void)
{
    TMOD |= 0x01;
    TH0 = 0x3C;
    TL0 = 0xB0;
    ET0 = 1;
    TR0 = 1;
}

void Timer0_ISR(void) interrupt 1
{
    TH0 = 0x3C;
    TL0 = 0xB0;
    time_cnt++;
    if(time_cnt >= 20)
    {
        time_cnt = 0;
        if(run_time)
        {
            sec++;
            if(sec >= 60)
            {
                sec = 0;
                min++;
                if(min >= 60)
                {
                    min = 0;
                    hour++;
                    if(hour >= 24)
                        hour = 0;
                }
            }
        }
    }
}

void Key_Scan(void)
{
    if(S2_TextTime == 0)
    {
        delay_ms(10);
        if(S2_TextTime == 0)
        {
            disp_text = ~disp_text;
            net = 0;
            k = 0;
            while(!S2_TextTime);
        }
    }
    if(S3_AdjustH == 0)
    {
        delay_ms(10);
        if(S3_AdjustH == 0)
        {
            hour = (hour + 1) % 24;
            while(!S3_AdjustH);
        }
    }
    if(S6_AdjustM == 0)
    {
        delay_ms(10);
        if(S6_AdjustM == 0)
        {
            min = (min + 1) % 60;
            while(!S6_AdjustM);
        }
    }
    if(S5_ScrollDir == 0)
    {
        delay_ms(10);
        if(S5_ScrollDir == 0)
        {
            scroll_reverse = ~scroll_reverse;
            while(!S5_ScrollDir);
        }
    }
}

void UART_Init(void)
{
    SCON = 0x50;
    PCON &= 0x7F;
    TMOD &= 0x0F;
    TMOD |= 0x20;
    TL1 = 0xF3;
    TH1 = 0xF3;
    ET1 = 0;
    TR1 = 1;
    RI = 0;
    TI = 0;
    EA = 1;
    ES = 1;
}

void UART_Key_Action(uchar key)
{
    if(key == 1)
    {
        disp_text = ~disp_text;
        net = 0;
        k = 0;
    }
    else if(key == 2)
    {
        min = (min + 1) % 60;
    }
    else if(key == 3)
    {
        hour = (hour + 1) % 24;
    }
    else if(key == 4)
    {
        scroll_reverse = ~scroll_reverse;
    }
}

void UART_ISR(void) interrupt 4
{
    uchar dat;

    if(RI)
    {
        dat = SBUF;
        RI = 0;
        uart_buf[0] = dat;

        if(dat >= '1' && dat <= '4')
            UART_Key_Action(dat - '0');
        else if(dat >= 1 && dat <= 4)
            UART_Key_Action(dat);
    }

    if(TI)
        TI = 0;
}

void main(void)
{

    k = 0;
    net = 0;
    P3 = 0xFF;

    Timer0_Init();
    UART_Init();
    EA = 1;

    while(1)
    {
        Key_Scan();

        if(disp_text == 1)
        {
            displayHANZI();
            delay(15);
            if(scroll_reverse)
            {
                if(net == 0)
                    net = len_of_hanzi * 32 - 1;
                else
                    net--;
            }
            else
            {
                net++;
                if(net >= len_of_hanzi * 32)
                    net = 0;
            }
        }
        else
        {
            Update_Num_Msg();
            displayNumScroll();
            delay(15);
            if(scroll_reverse)
            {
                if(k == 0)
                    k = len_of_msg * 8 - 1;
                else
                    k--;
            }
            else
            {
                k++;
                if(k >= len_of_msg * 8)
                    k = 0;
            }
        }
    }
}
