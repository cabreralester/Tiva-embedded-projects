#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "TM4C1294NCPDT.h"
#include "MyDefines.h"  // Your Definition Header File
#include "ez1294.h"     // ezTivaLIB

#define CW  0
#define CCW 1

void Setup_PWM(void);
void Setup_GPIO(void);

int main()
{
    uint16_t    cmp0, cmp90, cmp180, cmp5ptc, cmp;
    //bool        direction = CW;

    Setup_1294_16MHz();
    Setup_PWM();
    Setup_GPIO();

    cmp0    = 38999;   // CMP value for 0 degree
    cmp90   = 36999;   // CMP value for 90 degree
    cmp180  = 34999;   // CMP value for 180 degree
    cmp5ptc = 200;   // 5% of CMP between cmp0 ~ cmp180

    cmp = cmp0;

    // update PWM CMP register value in range of cmp180 ~ cmp0
    PWM0->_3_CMPA = cmp;
    PWM0->_0_CMPA = cmp;
    
    while(1){
       
    int sw1 = GPIOJ_AHB->DATA & _PIN0;
    int sw2 = GPIOJ_AHB->DATA & _PIN1;
       
        //both pressed to set at 90 degrees
        if ((sw1 == 0) && (sw2 == 0)){
           cmp = cmp90;
            
       } else if (sw2 == 0){
           if (cmp > cmp180) {
               cmp -= cmp5ptc;
               if (cmp < cmp180)
                   cmp = cmp180;       
           }
       }
       else if ( sw1 == 0){
           if (cmp < cmp0) {
               cmp += cmp5ptc;
               if (cmp > cmp0) 
                   cmp = cmp0;  
           }
       }
      PWM0->_3_CMPA = cmp;
      ezDelay(30);
    }
}
//------------------------------------------------------------------------------
// GPIO for PWM: PK4
    // M?PWM? M0PWM6 - PWM Module ? - 0, generator ? - 3, GENA/B - A, PWM? 6, PCTL = ?
    // SysClk = ? 16MHz, PWMDIV = /? , Freq for PWMTimer = ? Hz
    // PWM frequency = ? 50Hz
    // LOAD = ?40000
    // CMP  = ? 35000
void Setup_PWM(void)
{
    // 1. Enable Clock for PWM Module
    SYSCTL->RCGCPWM |= (_PWM_MODULE0 | _PWM_MODULE1);
    while((SYSCTL->PRPWM & (_PWM_MODULE0 | _PWM_MODULE1)) == (_PWM_MODULE0 | _PWM_MODULE1)){};
    // 2. Enable and Setup Clock Divider for PWM Timer
    PWM0->CC |=  (_PWM_1294_USEPWMDIV);                            // CC[8]:USEPWMDIV
    PWM0->CC &= ~(_PWM_1294_PWMDIV_MASK); // CC[2:0]=000 PWMDIV
    PWM0->CC |= (_PWMDIV_8 << _PWM_1294_PWMDIV_BIT); // CC[2:0]=divisor
    // 3. Disable PWM Blocks and Setup the Timer counting mode
    PWM0->_3_CTL |= 0x00; // Disable PWM Generator, and set to count down mode
    PWM0->_0_CTL |= 0x00;
    // 4. Configure LOAD, CMP, GEN values
    PWM0->_3_LOAD = 40000;
    PWM0->_3_CMPA = 0;
    PWM0->_3_GENA = (_PWM_GEN_ACT_PWM_HIGH << _PWM_GEN_ACTLOAD_BIT) | //_PWM_GEN_ACTLOAD_BIT 
                    (_PWM_GEN_ACT_PWM_LOW  << _PWM_GEN_ACTCMPAD_BIT); //_PWM_GEN_ACTCMPAD_BIT left-aligned PWM
    
    PWM0->_0_LOAD = 40000;
    PWM0->_0_CMPA = 0;
    PWM0->_0_GENA = (_PWM_GEN_ACT_PWM_HIGH << _PWM_GEN_ACTLOAD_BIT) | //_PWM_GEN_ACTLOAD_BIT 
                    (_PWM_GEN_ACT_PWM_LOW  << _PWM_GEN_ACTCMPAD_BIT); //_PWM_GEN_ACTCMPAD_BIT left-aligned PWM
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
    SYSCTL->RCGCGPIO |= (_PORTJ | _PORTK | _PORTF);
    
    // allow time for clock to stabilize (SYSCTL->PRGPIO & (_PORTs))
    while((SYSCTL->PRGPIO & (_PORTJ | _PORTK | _PORTF)) != (_PORTJ | _PORTK | _PORTF)){};
    // 2. Unlock GPIO only PD7, PF0 on TM4C123G; PD7 on TM4C1294 (GPIOx->LOCK = 0x4C4F434B; and GPIOx->CR = _PINs;)
    // 3. Set Analog Mode Select bits for each Port (GPIOx->AMSEL = _PINs; 0=digital, 1=analog)
    // 4. Set Port Control Register for each Port (GPIOx->PCTL = PMCn << _PTCL_PINn, check the PCTL table)
    GPIOF_AHB->PCTL = 0x06 << _PCTL_PIN0;
    GPIOK->PCTL = 0x06 << _PCTL_PIN4;
    
    // 5. Set Alternate Function Select bits for each Port (GPIOx->AFSEL = _PINs; 0=regular I/O, 1=PCTL peripheral)
    GPIOF_AHB->AFSEL = _PIN0;
    GPIOK->AFSEL = _PIN4;
    // 6. Set Output pins for each Port (Direction of the Pins: GPIOx->DIR = _PINs; 0=input, 1=output)
    // 7. Set PUR bits (internal Pull-Up Resistor), PDR (Pull-Down Resistor), ODR (Open Drain) for each Port (0: disable, 1=enable)
    GPIOJ_AHB->PUR = _PIN0 | _PIN1;
    
    // 8. Set Digital ENable register on all GPIO pins (GPIOx->DEN = _PINs; 0=disable, 1=enable)
    GPIOF_AHB->DEN = _PIN0;
    GPIOJ_AHB->DEN = _PIN0 | _PIN1;
    GPIOK->DEN = _PIN4;
}
