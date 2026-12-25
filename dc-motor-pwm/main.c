#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "TM4C1294NCPDT.h"
#include "MyDefines.h"  // Your Definitions Header File
#include "ez1294.h"

void Setup_PWM(void);
void Setup_GPIO(void);

int main(void)
{
    
    Setup_1294_96MHz();
    Setup_PWM();
    Setup_GPIO();
    
    //initialize array for duty cycle
    int i = 0;
    int cmpDuty[] = {0, 24000, 42000, 60000-1};
    int cmpcount = (sizeof(cmpDuty)/sizeof(cmpDuty[0]));
    
     // Set DIRA DIRB
    GPIOM->DATA |= _PIN0;
    GPIOM->DATA &= ~_PIN1;
    
    
    
    // SET initial duty cycle
    PWM0->_3_CMPA = cmpDuty[i];
    PWM0->_0_CMPA = cmpDuty[i];
    //initialize variables for falling edge detection
    bool sw1Prev = (GPIOJ_AHB->DATA & _PIN0) != 0;
    bool sw2Prev = (GPIOJ_AHB->DATA & _PIN1) != 0;
    
    //Initialize variable for SW2 
     
       
    while (1) {                                           // infinite while loop begins
      //sw1now = PJ0
        bool sw1now = (GPIOJ_AHB->DATA & _PIN0) != 0;
      //sw2now = PJ1
        bool sw2now = (GPIOJ_AHB->DATA & _PIN1) != 0;
          
//---------------------------------SW1 block------------------------------------      
        if ((sw1Prev == 1) && (sw1now == 0)){         //falling edge detection SW1 
                   i = i + 1;                         // array counter
                if ( i >= cmpcount ){ 
                    i = 0;
                }                    
            }    
         

   
// --------------------------------SW2 block ----------------------------------
        if ((sw2Prev == 1) && (sw2now ==0)) {                               // falling edge 
                    if (PWM0->_3_CMPA != 0 && PWM0->_0_CMPA != 0) {
                        PWM0->_3_CMPA = 0;
                        PWM0->_0_CMPA = 0;
                         
                        
                        ezDelay(2000);
                        GPIOM->DATA = GPIOM->DATA ^ _PIN0;
                        GPIOM->DATA = GPIOM->DATA ^ _PIN1;
                    }
                }
        
       sw1Prev = sw1now;                                                    //Update statuses
       sw2Prev = sw2now;
        
       // update cmp to pwms
        PWM0->_3_CMPA = cmpDuty[i];
        PWM0->_0_CMPA = cmpDuty[i];
        
    }
}

//------------------------------------------------------------------------------
// GPIO for PWM: PK4
    //M0PWM6 - PWM Module 0, generator 3, GENA, PWM6 , PCTL = GPIOK_AHB->PCTL = _PIN
    
    // SysClk = 96,000,000Hz, PWMDIV = /4, Freq for PWMTimer = 24 MHz
    // PWM frequency = 400Hz
    // LOAD = 0, 0.40, 0.70, 1.0
    // CMP  = 0, 24000, 42000, 60000

// GPIO for PWM: PF0
    // M0PWM0 - PWM Module 0 , generator 0, GENA , PWM0, PCTL = GPIOF->PCTL
   
    // SysClk = 96,000,000Hz, PWMDIV = /4, Freq for PWMTimer = 24MHz
    // PWM frequency = 400Hz
    // LOAD = 0, 0.40, 0.70, 1.0
    // CMP  = 0, 24000, 42000, 60000


void Setup_PWM(void)
{   // Create two PWMs, one for motor, one for LED

    // 1. Enable Clock for PWM Module
    SYSCTL->RCGCPWM |= (_PWM_MODULE0 | _PWM_MODULE1);
    while((SYSCTL->PRPWM & (_PWM_MODULE0 | _PWM_MODULE1)) == (_PWM_MODULE0 | _PWM_MODULE1)){};
    // 2. Enable and Setup Clock Divider for PWM Timer
    PWM0->CC |= (_PWM_1294_USEPWMDIV);                          // CC[8]:USEPWMDIV
    PWM0->CC &= ~(_PWM_1294_PWMDIV_MASK);                       // CC[2:0]=000 PWMDIV
    PWM0->CC |= (_PWMDIV_4 << _PWM_1294_PWMDIV_BIT);			// CC[2:0]=divisor
    // 3. Disable PWM Blocks and Setup the Timer counting mode
    PWM0->_3_CTL |= 0x00;                            // Disable PWM Generator, and set to count down mode
    PWM0->_0_CTL |= 0x00;                            // Disable PWM Generator, and set to count down mode
    // 4. Configure LOAD, CMP, GEN values
    PWM0->_3_LOAD = 60000;
    PWM0->_3_CMPA = 0;
    PWM0->_3_GENA = (_PWM_GEN_ACT_PWM_HIGH << _PWM_GEN_ACTCMPAD_BIT) |
                    (_PWM_GEN_ACT_PWM_LOW  << _PWM_GEN_ACTLOAD_BIT);    // Right-Aligned PWM

    PWM0->_0_LOAD = 60000;
    PWM0->_0_CMPA = 0;
    PWM0->_0_GENA = (_PWM_GEN_ACT_PWM_HIGH << _PWM_GEN_ACTCMPAD_BIT) |
                    (_PWM_GEN_ACT_PWM_LOW << _PWM_GEN_ACTLOAD_BIT);    // Right-Aligned PWM
    // 5. Enable PWM Blocks
    PWM0->_3_CTL |= _PWM_BLOCK_ENABLE | _PWM_COUNT_DOWN_MODE;
    PWM0->_0_CTL |= _PWM_BLOCK_ENABLE | _PWM_COUNT_DOWN_MODE;
    // 6. Enable PWM outputs on each PWM module
    PWM0->ENABLE = _PWM0 | _PWM6;
}
//------------------------------------------------------------------------------



void Setup_GPIO(void)
{
    // GPIO Initialization and Configuration
    // 1. Enable Clock to the GPIO Modules (SYSCTL->RCGCGPIO |= (_PORTs);)

    SYSCTL->RCGCGPIO |= (_PORTF | _PORTK | _PORTJ | _PORTM);

    // allow time for clock to stabilize (SYSCTL->PRGPIO & (_PORTs))
    while((SYSCTL->PRGPIO & (_PORTF | _PORTK | _PORTJ | _PORTM)) != (_PORTF | _PORTK | _PORTJ | _PORTM)){};
        
    // 2. Unlock GPIO only PD7, PF0 on TM4C123G; PD7 on TM4C1294 (GPIOx->LOCK = 0x4C4F434B; and GPIOx->CR = _PINs;)
    // 3. Set Analog Mode Select bits for each Port (GPIOx->AMSEL = _PINs;  0=digital, 1=analog)
    // 4. Set Port Control Register for each Port (GPIOx->PCTL = PMCn << _PTCL_PINn, check the PCTL table)
    
    GPIOF_AHB->PCTL = 0x06 << _PCTL_PIN0;
    GPIOK->PCTL = 0x06 << _PCTL_PIN4;
    
    // 5. Set Alternate Function Select bits for each Port (GPIOx->AFSEL = _PINs;  0=regular I/O, 1=PCTL peripheral)
    
    GPIOF_AHB->AFSEL = _PIN0;
    GPIOK->AFSEL = _PIN4;
    
    // 6. Set Output pins for each Port (Direction of the Pins: GPIOx->DIR = _PINs;  0=input, 1=output)
    GPIOM->DIR = _PIN0 | _PIN1;
        
    // 7. Set PUR bits (internal Pull-Up Resistor), PDR (Pull-Down Resistor), ODR (Open Drain) for each Port (0: disable, 1=enable)
    GPIOJ_AHB->PUR = _PIN0 | _PIN1;
    
    // 8. Set Digital ENable register on all port.pins (GPIOx->DEN = _PINs; 0=disable, 1=enable)
    GPIOF_AHB->DEN = _PIN0;
    GPIOK->DEN = _PIN4;
    GPIOJ_AHB->DEN = _PIN0 | _PIN1;
    GPIOM->DEN = _PIN0 | _PIN1;
    
}


    
    
//------------------------------------------------------------------------------

  
