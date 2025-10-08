/*
 * Switch.cpp
 *
 *  Created on: Nov 5, 2023
 *      Author:
 */
#include <ti/devices/msp/msp.h>
#include "../inc/LaunchPad.h"
// LaunchPad.h defines all the indices into the PINCM table
void Switch_Init(void){
    IOMUX->SECCFG.PINCM[PA24INDEX] = 0x00050081;
    IOMUX->SECCFG.PINCM[PA25INDEX] = 0x00050081;
    IOMUX->SECCFG.PINCM[PA26INDEX] = 0x00050081;
    IOMUX->SECCFG.PINCM[PA27INDEX] = 0x00050081;
    IOMUX->SECCFG.PINCM[PA28INDEX] = 0x00050081;
}

// return current state of switches
uint32_t Switch_In(void){
    return (GPIOA->DIN31_0 & 0x1F000000)>>24;
}
