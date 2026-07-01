#include "board.h"
#include "uart0.h"

#define UART0_RX_BUF_SIZE 16U

static volatile char  uart0RxBuf[UART0_RX_BUF_SIZE];
static volatile uchar uart0RxIndex = 0;
static volatile uchar uart0CommandReady = 0;
static volatile uchar uart0ByteCommand = 0;
static volatile uchar uart0ByteCommandReady = 0;

/*
 * Initialize UART0 as asynchronous serial, 9600 baud, 8 data bits,
 * no parity, 1 stop bit. USART0 uses location 1: RX=P0.2, TX=P0.3.
 */
void UART0_Init(void)
{
    PERCFG &= (uchar)~0x01;

    P0SEL |= 0x0C;
    P2DIR &= (uchar)~0xC0;

    U0CSR |= 0x80;
    U0CSR |= 0x40;
    U0GCR = (uchar)((U0GCR & (uchar)~0x1F) | 8);
    U0BAUD = 59;

    UTX0IF = 0;
    URX0IF = 0;

    URX0IE = 1;
    EA = 1;
}

void UART0_SendChar(char ch)
{
    U0DBUF = (uchar)ch;
    while(UTX0IF == 0)
    {
    }
    UTX0IF = 0;
}

void UART0_SendString(const char *str)
{
    while(*str != 0)
    {
        UART0_SendChar(*str);
        str++;
    }
}

/*
 * Copy one complete command out of the interrupt buffer.
 * The command terminator '#' is kept in the returned string.
 */
uchar UART0_FetchCommand(char *buffer, uchar bufferSize)
{
    uchar i;
    uchar len;
    uchar oldEA;

    if((bufferSize == 0) || (uart0CommandReady == 0))
    {
        return 0;
    }

    oldEA = EA;
    EA = 0;

    len = uart0RxIndex;
    if(len >= bufferSize)
    {
        len = (uchar)(bufferSize - 1U);
    }

    for(i = 0; i < len; i++)
    {
        buffer[i] = uart0RxBuf[i];
    }
    buffer[len] = 0;

    uart0RxIndex = 0;
    uart0CommandReady = 0;

    EA = oldEA;

    return len;
}

uchar UART0_FetchByteCommand(uchar *command)
{
    uchar oldEA;

    if((command == 0) || (uart0ByteCommandReady == 0))
    {
        return 0;
    }

    oldEA = EA;
    EA = 0;

    *command = uart0ByteCommand;
    uart0ByteCommand = 0;
    uart0ByteCommandReady = 0;

    EA = oldEA;

    return 1;
}

#pragma vector=URX0_VECTOR
__interrupt void UART0_ISR(void)
{
    char ch;

    URX0IF = 0;
    ch = (char)U0DBUF;

    /*
     * Raw byte commands used by the interrupt communication task:
     * 0x01 turns LED1 on, 0x02 turns LED1 off.
     */
    if(((uchar)ch == 0x01U) || ((uchar)ch == 0x02U))
    {
        uart0ByteCommand = (uchar)ch;
        uart0ByteCommandReady = 1;
        return;
    }

    /* XCOM may append CR/LF when "发送新行" is checked. Ignore them. */
    if((ch == '\r') || (ch == '\n'))
    {
        return;
    }

    if(uart0CommandReady)
    {
        return;
    }

    if(uart0RxIndex < (UART0_RX_BUF_SIZE - 1U))
    {
        uart0RxBuf[uart0RxIndex] = ch;
        uart0RxIndex++;
    }
    else
    {
        uart0RxIndex = 0;
    }

    if(ch == '#')
    {
        uart0CommandReady = 1;
    }
}
