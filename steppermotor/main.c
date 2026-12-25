#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include <TM4C1294NCPDT.h>
#include "MyDefines.h"
#include "ez1294.h"

void Setup_GPIO(void);

#define CW    0
#define CCW   1
void StepperMotor(int s, bool direction);
volatile uint32_t *Stepper = (uint32_t *)GPIOL + (_PIN0 | _PIN1 | _PIN2 | _PIN3);

//------------------------------------------------------------------------------
int main()
{
    int s = 85;
    int scw = 341;
    
    Setup_GPIO();
    *Stepper = 0x00; // Step 0 value

    while(1){
        // If users press SW1, rotate CW for 5 steps
    if ((GPIOJ_AHB->DATA & _PIN0) ==0) 
        {
        StepperMotor (s, CW);
        }
    // If users press SW2, rotate CCW for 5 steps
    else if ((GPIOJ_AHB->DATA & _PIN1) ==0) 
        {
        StepperMotor(scw, CCW); 
        }

        ezDelay(200);
    }
}
//------------------------------------------------------------------------------
void Setup_GPIO(void)
{
    // GPIO Initialization and Configuration
    // 1. Enable Clock to the GPIO Modules (SYSCTL->RCGCGPIO |= (_PORTs);)
    SYSCTL->RCGCGPIO |= (_PORTJ | _PORTL);
    // allow time for clock to stabilize (SYSCTL->PRGPIO)
    while ((SYSCTL->PRGPIO & (_PORTJ | _PORTL) ) != (_PORTJ | _PORTL) ){};
    // 2. Unlock GPIO only PD7, PF0 on TM4C123G; PD7, PE7 on TM4C1294 (GPIOx->LOCK = 0x4C4F434B; and GPIOx->CR = _PINs;)
    // 3. Set Analog Mode Select bits for each Port (GPIOx->AMSEL = _PINs; 0=digital, 1=analog)
    // 4. Set Port Control Register for each Port (GPIOx->PCTL = PMCn << _PTCL_PINn, check the PCTL table)
    // 5. Set Alternate Function Select bits for each Port (GPIOx->AFSEL = _PINs; 0=regular I/O, 1=PCTL peripheral)
    // 6. Set Output pins for each Port (Direction of the Pins: GPIOx->DIR = _PINs; 0=input, 1=output)
        GPIOL->DIR = _PIN0 | _PIN1 | _PIN2 | _PIN3;
    // 7. Set PUR bits for internal pull-up, PDR for pull-down reg, ODR for open drain (0: disable, 1=enable)
        GPIOJ_AHB->PUR = _PIN0 | _PIN1;
    // 8. Set Digital ENable register on all port.pins (GPIOx->DEN = _PINs; 0=disable, 1=enable)
        GPIOL->DEN = _PIN0 | _PIN1 | _PIN2 | _PIN3;
        GPIOJ_AHB->DEN = _PIN0 | _PIN1;
}
//------------------------------------------------------------------------------
uint8_t Steps1[] = {0x01, 0x01<<1, 0x01<<2, 0x01<<3};

void StepperMotor(int s, bool direction)
{
    //create varaible: i 
    //create static variable: idx = 0
    //set i to 0
    
    int i = 0;
    static int idx = 0;
    int stepsize = (sizeof(Steps1)/sizeof(Steps1[0]));
    //while-loop
    while (i < s){
     if ( direction == CW)
    {
        idx = idx + 1;
    }
    else {
        idx = idx -1;
    }
    
    
    //Check idx range
    if (idx < 0 )
    {
        idx = stepsize -1; 
    } 
    else if (idx >= stepsize) 
    {
        idx = 0; 
    }
       
    
    //set *Stepper to Steps1[idx] value
    //increase i by 1
    //delay for 10 ms
    //endwhile
    *Stepper = Steps1[idx];
    i++;
    ezDelay(10);
}

}
//------------------------------------------------------------------------------
