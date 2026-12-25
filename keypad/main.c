#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "TM4C1294NCPDT.h"
#include "MyDefines.h"
#include "ez1294.h"

char ReadKeypad(void);
void Setup_GPIO(void);

int main(void)
{
    PEZOBJ_LCD  lcd;
    char        str[100];
    uint32_t    i = 0;
    char        ch;

    Setup_GPIO();

    lcd = ezLCD_Create();
    ezLCD_Connect_DataPort(lcd, _PORTE, _ON_PIN_3_0);
    ezLCD_Connect_ENPin(lcd, _PORTD, _PIN7);
    ezLCD_Connect_RSPin(lcd, _PORTA, _PIN6);
    ezLCD_Connect_RWPin(lcd, _PORTM, _PIN4);

    ezLCD_Start(lcd);
    ezLCD_ClearDisplay(lcd);
    ezLCD_Position(lcd, 1,0);
    ezLCD_PrintString(lcd, "HELLO");

    while(1){
        ch = ReadKeypad();

        if (ch == '*') i *= 100;
        if (ch == '#') {
            i = 0;
            ezLCD_ClearDisplay(lcd);
        }
        if (ch >='0' && ch <= '9') i = i*10 + ch - '0';

        sprintf(str, "%d   ", i);
        ezLCD_Position(lcd, 0, 0);
        ezLCD_PrintString(lcd, str);

        ezDelay(100);
    }
}
//--------------------------------------------------------------
char Keypad[4][4]={         // Lookup Table for Keypad
    {'1','2','3','A'},
    {'4','5','6','B'},
    {'7','8','9','C'},
    {'*','0','#','D'}};

//volatile uint32_t *R1 = (uint32_t *)GPIOF_AHB + (_PIN3);
//volatile uint32_t *R2 = (uint32_t *)GPIOG_AHB + (_PIN0);
//volatile uint32_t *R3 = (uint32_t *)GPIOL + (_PIN4);
//volatile uint32_t *R4 = (uint32_t *)GPIOL + (_PIN5);
//volatile uint32_t *C1 = (uint32_t *)GPIOL + (_PIN0);
//volatile uint32_t *C2 = (uint32_t *)GPIOL + (_PIN1);
//volatile uint32_t *C3 = (uint32_t *)GPIOL + (_PIN2);
//volatile uint32_t *C4 = (uint32_t *)GPIOL + (_PIN3);

char ReadKeypad()
{
    int     row = 0x00;
    char    key = 0x00;
    static char    preKey = 0;

    // Code for Scanning Keypad
    while (row < 4){
//set R1 output to 1
    {
    GPIOF_AHB->DATA = GPIOF_AHB->DATA | _PIN3;
    }
//set R2 output to 1
    {
    GPIOG_AHB->DATA = GPIOG_AHB->DATA | _PIN0;
    }
//Set R3 output to 1
    {
        GPIOL->DATA = GPIOL->DATA | _PIN4;
    }
//set R4 output to 1
    {
        GPIOL->DATA = GPIOL->DATA | _PIN5;
    }

if  (row == 0)
    
    //set R1 output to 0
{
    GPIOF_AHB->DATA = GPIOF_AHB->DATA &~ _PIN3;
}   
else if ( row == 1)
    
    //set R2 output to 0
{
    GPIOG_AHB->DATA = GPIOG_AHB->DATA &~ _PIN0;
}   
else if (row == 2)
    
    //set R3 output to 0
{
    GPIOL->DATA = GPIOL->DATA &~ _PIN4;
}
else if (row == 3)

    //set R4 output to 0
{
    GPIOL->DATA = GPIOL->DATA &~ _PIN5;
}


    ezDelayUs(10);

if ((GPIOL->DATA & _PIN0) == 0)
//set key from KeyPad array[row, 0]
{
    key = Keypad[row][0];
    
}
else if ((GPIOL->DATA & _PIN1) == 0)
//set key from KeyPad array[row, 1]
{
    key = Keypad[row][1];
    
}
else if ((GPIOL->DATA & _PIN2) == 0)
//Set key from KeyPad array[row, 2]
{
    key = Keypad[row][2];
    
}
else if ((GPIOL->DATA & _PIN3) == 0)
//set key from KeyPad array[row, 3]
{
    key = Keypad[row][3];
    
}

//if key not equal to 0
//jump out while-loop
//increase row by 1
//endwhile   
if (key != 0) {
    break;
}

row = row +1;

}
if (key != preKey)

{
preKey = key;
} 

else (key = 0);    

return key;
}
//------------------------------------------------------------------------------
/*
Device      Port.Pins       DIR             DriveMode
LCD_RS      PA6             OUT/POS
LCD_RW      PM4             OUT/POS
LCD_E       PD7             OUT/POS
LCD_D4      PE0             OUT/POS     
LCD_D5      PE1             OUT/POS
LCD_D6      PE2             OUT/POS
LCD_D7      PE3             OUT/POS
R1          PF3             OUT/POS
R2          PG0             OUT/POS
R3          PL4             OUT/POS
R4          PL5             OUT/POS
C1          PL0             IN/POS
C2          PL1             IN/POS
C3          PL2             IN/POS
C4          PL3             IN/POS

PortA, PortD, PortE, PortF, PortG, PortL, PortM;
*/

void Setup_GPIO()
{
    // GPIO Initialization and Configuration
    // 1. Enable Clock to the GPIO Modules (SYSCTL->RCGCGPIO |= (_PORTs);)
    SYSCTL->RCGCGPIO |= (_PORTA | _PORTD | _PORTE | _PORTF | _PORTG | _PORTL | _PORTM);
    // allow time for clock to stabilize (SYSCTL->PRGPIO & (_PORTs))
    while ((SYSCTL->PRGPIO & (_PORTA | _PORTD | _PORTE | _PORTF | _PORTG | _PORTL | _PORTM)) != (_PORTA | _PORTD | _PORTE | _PORTF | _PORTG | _PORTL | _PORTM)) {};
    // 2. Unlock Port - PD7 & PF0 for TM4C123G ; PD7 & PE7 for TM4C1294
    GPIOD_AHB->LOCK = 0x4C4F434B;
    while( (GPIOD_AHB->LOCK & 0x01) == 0x01) {};
    *(((char*)GPIOD_AHB)+0x524) = 0x80;

    // 3. Set Analog Mode Select bits for each Port (GPIOx->AMSEL = _PINs;  0=digital, 1=analog)
    // 4. Set Port Control Register for each Port (GPIOx->PCTL = PMCn << _PTCL_PINn, check the PCTL table)
    // 5. Set Alternate Function Select bits for each Port (GPIOx->AFSEL = _PINs;  0=regular I/O, 1=PCTL peripheral)
    // 6. Set Output pins for each Port (Direction of the Pins: GPIOx->DIR = _PINs;  0=input, 1=output)
    GPIOA_AHB->DIR = _PIN6;
    GPIOD_AHB->DIR = _PIN7;
    GPIOE_AHB->DIR = _PIN0 | _PIN1 | _PIN2 | _PIN3;
    GPIOF_AHB->DIR = _PIN3;
    GPIOG_AHB->DIR = _PIN0;
    GPIOL->DIR = _PIN4 | _PIN5;
    GPIOM->DIR = _PIN4;
        
        
    // 7. Set PUR bits (internal Pull-Up Resistor), PDR (Pull-Down Resistor), ODR (Open Drain) for each Port (0: disable, 1=enable)
    GPIOL->PUR = _PIN0 | _PIN1 | _PIN2 | _PIN3;
    // 8. Set Digital ENable register on all port.pins (GPIOx->DEN = _PINs; 0=disable, 1=enable)
    GPIOA_AHB->DEN = _PIN6;
    GPIOD_AHB->DEN = _PIN7;
    GPIOE_AHB->DEN = _PIN0 | _PIN1 | _PIN2 | _PIN3;
    GPIOF_AHB->DEN = _PIN3;
    GPIOG_AHB->DEN = _PIN0;
    GPIOL->DEN = _PIN0 | _PIN1 | _PIN2 | _PIN3 | _PIN4 | _PIN5;
    GPIOM->DEN = _PIN4;
}
