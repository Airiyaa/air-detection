#include "board.h"
#include "uart0.h"

/*
 * Task 4: PC controls LED1/LED2 through UART text commands.
 *
 * UART settings:
 * - 9600 baud
 * - 8 data bits
 * - no parity
 * - 1 stop bit
 *
 * Commands:
 * - L1# : toggle LED1, return "L1"
 * - L2# : toggle LED2, return "L2"
 * - A1# : turn LED1 and LED2 on
 * - A2# : turn LED1 and LED2 off
 */
static uchar StringEquals(const char *a, const char *b)
{
    while((*a != 0) && (*b != 0))
    {
        if(*a != *b)
        {
            return 0;
        }

        a++;
        b++;
    }

    return (*a == *b) ? 1 : 0;
}

static void HandleCommand(const char *cmd)
{
    if(StringEquals(cmd, "L1#"))
    {
        Board_ToggleLed1();
        UART0_SendString("L1\r\n");
    }
    else if(StringEquals(cmd, "L2#"))
    {
        Board_ToggleLed2();
        UART0_SendString("L2\r\n");
    }
    else if(StringEquals(cmd, "A1#"))
    {
        Board_SetLed12(1);
        UART0_SendString("LEDs 1,2 are all on.\r\n");
    }
    else if(StringEquals(cmd, "A2#"))
    {
        Board_SetLed12(0);
        UART0_SendString("LEDs 1,2 are all off.\r\n");
    }
    else
    {
        UART0_SendString("Unknown command.\r\n");
    }
}

void main(void)
{
    char command[16];

    Board_SetClock32MHz();
    Board_Init();
    Buzzer_Off();

    UART0_Init();

    UART0_SendString("\r\nUART LED command task ready.\r\n");
    UART0_SendString("Commands: L1# L2# A1# A2#\r\n");

    while(1)
    {
        if(UART0_FetchCommand(command, sizeof(command)))
        {
            HandleCommand(command);
        }

        Buzzer_Off();
    }
}
