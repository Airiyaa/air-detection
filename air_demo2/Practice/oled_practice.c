#include <ioCC2530.h>

#define uint unsigned int
#define uchar unsigned char

#define BEEP     P1_7
#define LED2     P0_1
#define OLED_SCL P1_2
#define OLED_SDA P1_3

void DelayUS(uint us);
void DelayMS(uint ms);
void Board_Init(void);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowString(uchar x, uchar y, char *str);
void OLED_ShowNum(uchar x, uchar y, uint num, uchar len);

void DelayUS(uint us)
{
    volatile uint i;
    while(us--)
    {
        for(i = 0; i < 2; i++);
    }
}

void DelayMS(uint ms)
{
    volatile uint i;
    while(ms--)
    {
        for(i = 0; i < 535; i++);
    }
}

void Board_Init(void)
{
    P0SEL &= ~0x02;      /* P0_1 as GPIO */
    P0DIR |= 0x02;       /* P0_1 as output */

    P1SEL &= ~0x8C;      /* P1_2, P1_3, P1_7 as GPIO */
    P1DIR |= 0x8C;       /* P1_2, P1_3, P1_7 as output */

    BEEP = 0;            /* buzzer off */
    //LED2 = 1;            /* LED off, active low */
    OLED_SCL = 1;
    OLED_SDA = 1;
}

static void IIC_Delay(void)
{
    DelayUS(4);
}

static void IIC_Start(void)
{
    OLED_SDA = 1;
    OLED_SCL = 1;
    IIC_Delay();
    OLED_SDA = 0;
    IIC_Delay();
    OLED_SCL = 0;
}

static void IIC_Stop(void)
{
    OLED_SDA = 0;
    OLED_SCL = 1;
    IIC_Delay();
    OLED_SDA = 1;
    IIC_Delay();
}

static void IIC_WaitAck(void)
{
    OLED_SCL = 1;
    IIC_Delay();
    OLED_SCL = 0;
}

static void IIC_WriteByte(uchar dat)
{
    uchar i;

    for(i = 0; i < 8; i++)
    {
        OLED_SCL = 0;
        OLED_SDA = (dat & 0x80) ? 1 : 0;
        IIC_Delay();
        OLED_SCL = 1;
        IIC_Delay();
        dat <<= 1;
    }
    OLED_SCL = 0;
}

static void OLED_Write(uchar dat, uchar isData)
{
    IIC_Start();
    IIC_WriteByte(0x78);
    IIC_WaitAck();
    IIC_WriteByte(isData ? 0x40 : 0x00);
    IIC_WaitAck();
    IIC_WriteByte(dat);
    IIC_WaitAck();
    IIC_Stop();
}

static void OLED_SetPos(uchar x, uchar y)
{
    OLED_Write(0xB0 + y, 0);
    OLED_Write(((x & 0xF0) >> 4) | 0x10, 0);
    OLED_Write(x & 0x0F, 0);
}

void OLED_Clear(void)
{
    uchar page;
    uchar col;

    for(page = 0; page < 8; page++)
    {
        OLED_SetPos(0, page);
        for(col = 0; col < 128; col++)
        {
            OLED_Write(0x00, 1);
        }
    }
}

void OLED_Init(void)
{
    OLED_Write(0xAE, 0);
    OLED_Write(0x00, 0);
    OLED_Write(0x10, 0);
    OLED_Write(0x40, 0);
    OLED_Write(0xB0, 0);
    OLED_Write(0x81, 0);
    OLED_Write(0xFF, 0);
    OLED_Write(0xA1, 0);
    OLED_Write(0xA6, 0);
    OLED_Write(0xA8, 0);
    OLED_Write(0x3F, 0);
    OLED_Write(0xC8, 0);
    OLED_Write(0xD3, 0);
    OLED_Write(0x00, 0);
    OLED_Write(0xD5, 0);
    OLED_Write(0x80, 0);
    OLED_Write(0xD9, 0);
    OLED_Write(0xF1, 0);
    OLED_Write(0xDA, 0);
    OLED_Write(0x12, 0);
    OLED_Write(0xDB, 0);
    OLED_Write(0x30, 0);
    OLED_Write(0x8D, 0);
    OLED_Write(0x14, 0);
    OLED_Write(0xAF, 0);
    OLED_Clear();
}

static void OLED_GetFont(char ch, uchar buf[6])
{
    uchar i;

    for(i = 0; i < 6; i++)
    {
        buf[i] = 0x00;
    }

    switch(ch)
    {
    case ' ':
        break;
    case 'A':
        buf[0] = 0x7E; buf[1] = 0x11; buf[2] = 0x11; buf[3] = 0x11; buf[4] = 0x7E; break;
    case 'B':
        buf[0] = 0x7F; buf[1] = 0x49; buf[2] = 0x49; buf[3] = 0x49; buf[4] = 0x36; break;
    case 'C':
        buf[0] = 0x3E; buf[1] = 0x41; buf[2] = 0x41; buf[3] = 0x41; buf[4] = 0x22; break;
    case 'D':
        buf[0] = 0x7F; buf[1] = 0x41; buf[2] = 0x41; buf[3] = 0x22; buf[4] = 0x1C; break;
    case 'E':
        buf[0] = 0x7F; buf[1] = 0x49; buf[2] = 0x49; buf[3] = 0x49; buf[4] = 0x41; break;
    case 'F':
        buf[0] = 0x7F; buf[1] = 0x09; buf[2] = 0x09; buf[3] = 0x09; buf[4] = 0x01; break;
    case 'I':
        buf[1] = 0x41; buf[2] = 0x7F; buf[3] = 0x41; break;
    case 'L':
        buf[0] = 0x7F; buf[1] = 0x40; buf[2] = 0x40; buf[3] = 0x40; buf[4] = 0x40; break;
    case 'M':
        buf[0] = 0x7F; buf[1] = 0x02; buf[2] = 0x0C; buf[3] = 0x02; buf[4] = 0x7F; break;
    case 'N':
        buf[0] = 0x7F; buf[1] = 0x02; buf[2] = 0x04; buf[3] = 0x08; buf[4] = 0x7F; break;
    case 'O':
        buf[0] = 0x3E; buf[1] = 0x41; buf[2] = 0x41; buf[3] = 0x41; buf[4] = 0x3E; break;
    case 'P':
        buf[0] = 0x7F; buf[1] = 0x09; buf[2] = 0x09; buf[3] = 0x09; buf[4] = 0x06; break;
    case 'R':
        buf[0] = 0x7F; buf[1] = 0x09; buf[2] = 0x19; buf[3] = 0x29; buf[4] = 0x46; break;
    case 'S':
        buf[0] = 0x46; buf[1] = 0x49; buf[2] = 0x49; buf[3] = 0x49; buf[4] = 0x31; break;
    case 'T':
        buf[0] = 0x01; buf[1] = 0x01; buf[2] = 0x7F; buf[3] = 0x01; buf[4] = 0x01; break;
    case 'U':
        buf[0] = 0x3F; buf[1] = 0x40; buf[2] = 0x40; buf[3] = 0x40; buf[4] = 0x3F; break;
    case '0':
        buf[0] = 0x3E; buf[1] = 0x51; buf[2] = 0x49; buf[3] = 0x45; buf[4] = 0x3E; break;
    case '1':
        buf[1] = 0x42; buf[2] = 0x7F; buf[3] = 0x40; break;
    case '2':
        buf[0] = 0x42; buf[1] = 0x61; buf[2] = 0x51; buf[3] = 0x49; buf[4] = 0x46; break;
    case '3':
        buf[0] = 0x21; buf[1] = 0x41; buf[2] = 0x45; buf[3] = 0x4B; buf[4] = 0x31; break;
    case '4':
        buf[0] = 0x18; buf[1] = 0x14; buf[2] = 0x12; buf[3] = 0x7F; buf[4] = 0x10; break;
    case '5':
        buf[0] = 0x27; buf[1] = 0x45; buf[2] = 0x45; buf[3] = 0x45; buf[4] = 0x39; break;
    case '6':
        buf[0] = 0x3C; buf[1] = 0x4A; buf[2] = 0x49; buf[3] = 0x49; buf[4] = 0x30; break;
    case '7':
        buf[0] = 0x01; buf[1] = 0x71; buf[2] = 0x09; buf[3] = 0x05; buf[4] = 0x03; break;
    case '8':
        buf[0] = 0x36; buf[1] = 0x49; buf[2] = 0x49; buf[3] = 0x49; buf[4] = 0x36; break;
    case '9':
        buf[0] = 0x06; buf[1] = 0x49; buf[2] = 0x49; buf[3] = 0x29; buf[4] = 0x1E; break;
    case ':':
        buf[1] = 0x36; buf[2] = 0x36; break;
    case '-':
        buf[0] = 0x08; buf[1] = 0x08; buf[2] = 0x08; buf[3] = 0x08; buf[4] = 0x08; break;
    default:
        break;
    }
}

static void OLED_ShowChar(uchar x, uchar y, char ch)
{
    uchar i;
    uchar glyph[6];

    OLED_GetFont(ch, glyph);
    OLED_SetPos(x, y);
    for(i = 0; i < 6; i++)
    {
        OLED_Write(glyph[i], 1);
    }
}

void OLED_ShowString(uchar x, uchar y, char *str)
{
    while(*str != '\0')
    {
        OLED_ShowChar(x, y, *str);
        x += 6;
        if(x > 122)
        {
            x = 0;
            y++;
        }
        str++;
    }
}

void OLED_ShowNum(uchar x, uchar y, uint num, uchar len)
{
    uchar i;
    uint div = 1;

    for(i = 1; i < len; i++)
    {
        div *= 10;
    }

    for(i = 0; i < len; i++)
    {
        OLED_ShowChar(x + i * 6, y, (num / div) % 10 + '0');
        div /= 10;
    }
}

void main(void)
{
    uint count = 0;

    Board_Init();
    OLED_Init();

    /* Practice area: change these lines first. */
    OLED_ShowString(0, 0, "OLED TEST");
    OLED_ShowString(0, 2, "BEEP OFF");
    OLED_ShowString(0, 4, "NUM:");

    while(1)
    {
        BEEP = 0;

        /* Practice area: change x, y, num, len. */
        OLED_ShowNum(30, 4, count, 4);
        LED2 = !LED2;

        count++;
        if(count > 9999)
        {
            count = 0;
        }

        DelayMS(500);
    }
}
