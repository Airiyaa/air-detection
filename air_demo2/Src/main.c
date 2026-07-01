#include "board.h"
#include "key.h"
#include "uart0.h"

/*
 * Afternoon final task:
 * 1. Press S5: board sends "OK" to PC through UART0.
 * 2. PC sends raw byte 0x01: LED1 turns on.
 * 3. PC sends raw byte 0x02: LED1 turns off.
 *
 * Notes:
 * - UART receive is handled by interrupt inside uart0.c.
 * - S5/S6 key interrupt configuration is handled inside key.c.
 * - main.c only coordinates modules and does not directly configure registers.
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
         * Key_Update keeps one-press-one-event debounce behavior.
         * The key interrupt remains enabled; this update makes the result stable
         * on boards where the mechanical key edge is not very clean.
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
