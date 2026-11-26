#ifndef __MAIN_H
#define __MAIN_H

#include "stm32f10x.h"
#include "pid.h"

#define ON 0
#define OFF 1

typedef union _CREATBYTE_
{
    uint8_t Byte;
    struct
    {
        uint8_t b0 : 1;
        uint8_t b1 : 1;
        uint8_t b2 : 1;
        uint8_t b3 : 1;
        uint8_t b4 : 1;
        uint8_t b5 : 1;
        uint8_t b6 : 1;
        uint8_t b7 : 1;
    } bits;
}CreatByte;

#ifndef __MAIN_C
extern CreatByte Flag;
extern uint8_t setFlag;
extern int16_t kp; // Proportional gain
extern int16_t ki; // Integral gain
extern int16_t kd; // Derivative gain
extern char dis0[16];
extern PID_State_Def *PID_State;
extern volatile uint8_t uartReportFlag;
extern volatile uint16_t buzzerTimeMs;
#endif

#define refreshFlag Flag.bits.b0
#define startFlag Flag.bits.b1

void Set_PID_Parameter(void);
void Display_Temp(void);
void Display_SetPid(void);
void UART_ReportTemperature(void);

#endif /* __MAIN_H */

