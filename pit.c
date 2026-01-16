#include "MKL05Z4.h"
#include "timer.h"

volatile uint8_t tick_1s = 0;

void PIT_Init_1s(void)
{
    SIM->SCGC6 |= SIM_SCGC6_PIT_MASK;

    PIT->MCR = 0x00; // enable PIT, run in debug

    // Bus clock ˜ 20.97 MHz ? 1 second
    PIT->CHANNEL[0].LDVAL = 20971520 - 1;

    PIT->CHANNEL[0].TCTRL = PIT_TCTRL_TIE_MASK | PIT_TCTRL_TEN_MASK;

    NVIC_ClearPendingIRQ(PIT_IRQn);
    NVIC_EnableIRQ(PIT_IRQn);
}

void PIT_IRQHandler(void)
{
    PIT->CHANNEL[0].TFLG = PIT_TFLG_TIF_MASK; // clear interrupt flag
    tick_1s = 1;
}
