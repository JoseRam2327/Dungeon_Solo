// Sound.cpp
// Runs on MSPM0
// Sound assets in sounds/sounds.h
// Jonathan Valvano
// 11/15/2021 
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "Sound.h"
#include "MySounds.h"
#include "sounds/sounds.h"
#include "../inc/DAC5.h"
#include "../inc/Timer.h"

extern uint8_t schoice;


// initialize a 11kHz SysTick, however no sound should be started
// initialize any global variables
// Initialize the 5 bit DAC
void Sound_Init(uint32_t period, uint32_t priority){
  // write this
    SysTick->CTRL = 0x00;
    SysTick->LOAD = 10000;//(40000/period)-1;
    SCB->SHP[1] = (SCB->SHP[1] & (~0xC0000000)) | priority<<30;
    SysTick->VAL = 0;
    SysTick->CTRL = 0x07;
    __enable_irq();
}



extern "C" void SysTick_Handler(void);
void SysTick_Handler(void){
    static uint16_t i = 0;
  // write this
  // output one value to DAC
if (schoice == 1) {
    i++;
    DAC5_Out(SwordWoosh[i]);
   if (i>=3131) {
       i=0;
       schoice = 0;
       Sound_Stop();
   }  //shoot
}

if (schoice == 2) {
    i++;
    DAC5_Out(MonsterGrowl[i]);
    if (i>=7165) {
           i=0;
           schoice = 0;
           Sound_Stop();
          }
}
}

//******* Sound_Start ************
// This function does not output to the DAC. 
// Rather, it sets a pointer and counter, and then enables the SysTick interrupt.
// It starts the sound, and the SysTick ISR does the output
// feel free to change the parameters
// Sound should play once and stop
// Input: pt is a pointer to an array of DAC outputs
//        count is the length of the array
// Output: none
// special cases: as you wish to implement
void Sound_Start(uint32_t period){
  // write this
  // set reload value
    SysTick->LOAD = period;
    SysTick->VAL = 1;

  // write any value to VAL, cause reload
}
void Sound_Stop(void){
  // either set LOAD to 0 or clear bit 1 in CTRL
  // write this
    SysTick->LOAD = 0;
}
