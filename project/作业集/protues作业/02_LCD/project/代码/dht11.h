#ifndef __DHT11_H__
#define __DHT11_H__

#include <REG52.H>

typedef struct
{
    unsigned char temp_i;
    unsigned char temp_d;
    unsigned char humi_i;
    unsigned char humi_d;
    unsigned char check;
    unsigned char err;
    unsigned char ok;
} dht11_t;

void DHT11_delay_us(unsigned char n);
void DHT11_delay_ms(unsigned int z);
void DHT11_start(void);
unsigned char DHT11_rec_byte(void);
dht11_t DHT11_receive(void);

#endif
