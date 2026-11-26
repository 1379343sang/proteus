#ifndef __DHT11_H__
#define __DHT11_H__

#include <REG52.H>

#define uchar unsigned char
#define uint unsigned int

typedef struct
{
    uchar temp_i;
    uchar temp_d;
    uchar humi_i;
    uchar humi_d;
    uchar check;
    uchar err;
    uchar ok;
} dht11_t;

void DelayUs(uint us);
void DelayMs(uint ms);
void DHT11_start(void);
unsigned char DHT11_rec_byte(void);
dht11_t DHT11_receive(void);

#endif
