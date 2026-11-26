#include "dht11.h"

sbit Data = P1^7;

void DHT11_delay_us(unsigned char n)
{
    while (--n);
}

void DHT11_delay_ms(unsigned int z)
{
    unsigned int i;
    unsigned int j;

    for (i = z; i > 0; i--)
    {
        for (j = 110; j > 0; j--);
    }
}

void DHT11_start(void)
{
    Data = 1;
    DHT11_delay_us(2);
    Data = 0;
    DHT11_delay_ms(30);
    Data = 1;
    DHT11_delay_us(30);
}

unsigned char DHT11_rec_byte(void)
{
    unsigned char i;
    unsigned char dat = 0;

    for (i = 0; i < 8; i++)
    {
        while (!Data);
        DHT11_delay_us(8);
        dat <<= 1;
        if (Data == 1)
        {
            dat += 1;
        }
        while (Data);
    }

    return dat;
}

dht11_t DHT11_receive(void)
{
    unsigned char R_H;
    unsigned char R_L;
    unsigned char T_H;
    unsigned char T_L;
    unsigned char revise;
    dht11_t dht11;

    dht11.temp_i = 0;
    dht11.temp_d = 0;
    dht11.humi_i = 0;
    dht11.humi_d = 0;
    dht11.check = 0;
    dht11.err = 0;
    dht11.ok = 0;

    DHT11_start();

    if (Data == 0)
    {
        while (Data == 0);
        DHT11_delay_us(40);

        R_H = DHT11_rec_byte();
        R_L = DHT11_rec_byte();
        T_H = DHT11_rec_byte();
        T_L = DHT11_rec_byte();
        revise = DHT11_rec_byte();

        DHT11_delay_us(25);

        dht11.humi_i = R_H;
        dht11.humi_d = R_L;
        dht11.temp_i = T_H;
        dht11.temp_d = T_L;
        dht11.check = revise;

        if ((unsigned char)(R_H + R_L + T_H + T_L) == revise)
        {
            dht11.ok = 1;
        }
        else
        {
            dht11.err = 9;
        }
    }
    else
    {
        dht11.err = 1;
    }

    return dht11;
}
