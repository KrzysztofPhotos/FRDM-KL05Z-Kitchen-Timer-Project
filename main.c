#include "MKL05Z4.h"
#include "lcd1602.h"
#include "timer.h"     
#include <stdio.h>
#include <stdint.h>

/* ==========================================
   HARDWARE DEFINITIONS
   ========================================== */
#define BTN_SET     1   // PTB1 
#define BTN_START   5   // PTB5 
#define BTN_RESET   2   // PTB2 
#define RED_LED     8   // PTB8

/* CHANGED: Speaker is now on PTB7 */
#define SPEAKER_PIN 7   // PTB7 corresponds to TPM0_CH2

/* ==========================================
   MUSIC NOTES (Frequencies in Hz)
   ========================================== */
#define NOTE_C5  523
#define NOTE_E5  659
#define NOTE_G5  784
#define NOTE_C6  1047
#define NOTE_A5  880

/* ==========================================
   STATES & GLOBALS
   ========================================== */
typedef enum {
    IDLE = 0,
    SET,
    RUN,
    DONE
} state_t;

volatile uint16_t seconds = 0;
static uint16_t last_display = 0xFFFF;
static state_t state = IDLE;

/* ==========================================
   SPEAKER DRIVER (PWM on PTB7 / TPM0_CH2)
   ========================================== */
void Speaker_Init(void) {
    // 1. Enable Clock for Port B and TPM0
    SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;
    SIM->SCGC6 |= SIM_SCGC6_TPM0_MASK;

    // 2. Configure PTB7 as TPM0_CH2 (Alt 2 function)
    PORTB->PCR[SPEAKER_PIN] = PORT_PCR_MUX(2);

    // 3. Select Clock Source for TPM (MCGFLLCLK or MCGPLLCLK/2)
    SIM->SOPT2 |= SIM_SOPT2_TPMSRC(1);

    // 4. Set Prescaler to 16
    TPM0->SC = TPM_SC_PS(4); 

    // 5. Setup PWM Mode on Channel 2 (PTB7)
    // We use CONTROLS[2] because PTB7 is mapped to Channel 2
    TPM0->CONTROLS[2].CnSC = TPM_CnSC_MSB_MASK | TPM_CnSC_ELSB_MASK;

    // 6. Reset Modulo (Silent initially)
    TPM0->MOD = 0;
    
    // 7. Enable Counter
    TPM0->SC |= TPM_SC_CMOD(1);
}

void Speaker_Tone(uint32_t frequency) {
    if (frequency == 0) {
        TPM0->MOD = 0;
        TPM0->CONTROLS[2].CnV = 0; // Turn off Channel 2
        return;
    }

    // Calculate Timer Period
    // Formula: Clock / (Prescaler * Frequency)
    // 20,971,520 / 16 = ~1,310,720
    uint32_t ticks = 1310720 / frequency;

    TPM0->MOD = ticks;
    
    // Set Duty Cycle to 50% on Channel 2
    TPM0->CONTROLS[2].CnV = ticks / 2; 
}

void Speaker_Mute(void) {
    TPM0->CONTROLS[2].CnV = 0; // Set Channel 2 duty to 0
}

/* ==========================================
   HELPER FUNCTIONS
   ========================================== */
static void lcd_show(state_t st, uint16_t sec)
{
    if (sec == last_display && st != DONE) return;
    last_display = sec;

    char buf[17];
    uint8_t m = sec / 60;
    uint8_t s = sec % 60;

    LCD1602_SetCursor(0,1);

    switch (st) {
        case IDLE: sprintf(buf, "IDLE %02d:%02d ", m, s); break;
        case SET:  sprintf(buf, "SET  %02d:%02d ", m, s); break;
        case RUN:  sprintf(buf, "RUN  %02d:%02d ", m, s); break;
        case DONE: sprintf(buf, "DONE 00:00 "); break;
    }
    LCD1602_Print(buf);
}

static int button_press(uint8_t pin)
{
    if (!(PTB->PDIR & (1 << pin))) {
        while (!(PTB->PDIR & (1 << pin))); // Wait release
        return 1;
    }
    return 0;
}

/* ==========================================
   MAIN FUNCTION
   ========================================== */
int main(void)
{
    /* 1. Hardware Init */
    SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;

    /* Buttons */
    PORTB->PCR[BTN_SET]   = PORT_PCR_MUX(1)|PORT_PCR_PE_MASK|PORT_PCR_PS_MASK;
    PORTB->PCR[BTN_START] = PORT_PCR_MUX(1)|PORT_PCR_PE_MASK|PORT_PCR_PS_MASK;
    PORTB->PCR[BTN_RESET] = PORT_PCR_MUX(1)|PORT_PCR_PE_MASK|PORT_PCR_PS_MASK;

    /* LED */
    PORTB->PCR[RED_LED] = PORT_PCR_MUX(1);
    PTB->PDDR |= (1 << RED_LED);
    PTB->PSOR |= (1 << RED_LED); // OFF

    /* LCD */
    LCD1602_Init();
    LCD1602_Backlight(TRUE);
    LCD1602_ClearAll();
    LCD1602_SetCursor(0,0);
    LCD1602_Print("Kitchen Timer");

    /* Speaker & Timer */
    Speaker_Init();
    PIT_Init_1s();
    
    lcd_show(IDLE, 0);

    /* Melody State Tracker */
    int melody_step = 0;

    while (1)
    {
        /* --- BUTTON: SET --- */
        if (button_press(BTN_SET) && (state == IDLE || state == SET)) {
            seconds += 60;
            if (seconds > 5999) seconds = 5999;
            state = SET;
            lcd_show(state, seconds);
        }

        /* --- BUTTON: START/PAUSE --- */
        if (button_press(BTN_START) && seconds > 0) {
            state = (state == RUN) ? SET : RUN;
            lcd_show(state, seconds);
        }

        /* --- BUTTON: RESET --- */
        if (button_press(BTN_RESET)) {
            seconds = 0;
            state = IDLE;
            PTB->PSOR |= (1 << RED_LED); // LED OFF
            Speaker_Mute();              // Silence
            melody_step = 0;
            lcd_show(state, seconds);
        }

        /* --- 1 SECOND TICK --- */
        if (tick_1s) {
            tick_1s = 0;

            if (state == RUN && seconds > 0) {
                seconds--;
                lcd_show(state, seconds);

                if (seconds == 0) {
                    state = DONE;
                }
            }

            if (state == DONE) {
                PTB->PTOR |= (1 << RED_LED); // Blink LED
                lcd_show(state, 0);

                /* --- PLAY MUSIC --- */
                switch (melody_step) {
                    case 0: Speaker_Tone(NOTE_C5); break;
                    case 1: Speaker_Tone(NOTE_E5); break;
                    case 2: Speaker_Tone(NOTE_G5); break;
                    case 3: Speaker_Tone(NOTE_C6); break;
                    default: Speaker_Mute(); break;
                }

                melody_step++;
                if (melody_step > 4) melody_step = 0; // Loop song
                
            } else {
                Speaker_Mute();
            }
        }
    }
}