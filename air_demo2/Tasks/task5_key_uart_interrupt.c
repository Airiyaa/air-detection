#include "board.h"
#include "key.h"
#include "uart0.h"

/*
 * Task 5: key interrupt and UART interrupt communication.
 *
 * Requirements:
 * 1. Press S5: board sends "OK" to PC.
 * 2. PC sends raw byte 0x01: LED1 turns on.
 * 3. PC sends raw byte 0x02: LED1 turns off.
 *
 * Test note:
 * Enable hex send in the serial assistant before sending 01 or 02.
 */
void main(void)
{
    uchar keyEvent;
    uchar byteCommand;

    Board_SetClock32MHz();
    Board_Init();
    Buzzer_Off();

    UART0_Init();
    Key_InitState();

    UART0_SendString("\r\nUART key interrupt task ready.\r\n");
    UART0_SendString("S5 -> OK. Hex 01 -> LED1 ON. Hex 02 -> LED1 OFF.\r\n");

    while(1)
    {
        /*
         * The key interrupt is enabled in key.c.
         * Key_Update adds debounce and one-press-one-event behavior.
         */
        Key_Update();

        keyEvent = Key_FetchPressedEvent();
        if(keyEvent & 0x01)
        {
            UART0_SendString("OK\r\n");
        }

        if(UART0_FetchByteCommand(&byteCommand))
        {
            if(byteCommand == 0x01U)
            {
                Board_SetLed1(1);
                UART0_SendString("LED1 ON\r\n");
            }
            else if(byteCommand == 0x02U)
            {
                Board_SetLed1(0);
                UART0_SendString("LED1 OFF\r\n");
            }
        }

        Buzzer_Off();
    }
}
