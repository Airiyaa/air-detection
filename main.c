#include <ioCC2530.h> 					
#define uint unsigned int 
#define uchar unsigned char 

#define LED1 P1_4  // LED1: P1_4, according to CC2530 board PDF
#define LED2 P0_1  // LED2: P0_1, according to CC2530 board PDF
#define BEEP P1_7  // Buzzer: P1_7, according to CC2530 board PDF
#define OLED_SCL P1_2
#define OLED_SDA P1_3

void DelayMS(uint ms);
void DelayUS(uint us);
void InitIO(void);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowString(uchar x, uchar y, char *str);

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

void IIC_Delay(void)
{
    DelayUS(4);
}

void IIC_Start(void)
{
    OLED_SDA = 1;
    OLED_SCL = 1;
    IIC_Delay();
    OLED_SDA = 0;
    IIC_Delay();
    OLED_SCL = 0;
}

void IIC_Stop(void)
{
    OLED_SDA = 0;
    OLED_SCL = 1;
    IIC_Delay();
    OLED_SDA = 1;
    IIC_Delay();
}

void IIC_WaitAck(void)
{
    OLED_SCL = 1;
    IIC_Delay();
    OLED_SCL = 0;
}

void IIC_WriteByte(uchar dat)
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

void OLED_Write(uchar dat, uchar isData)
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

void OLED_SetPos(uchar x, uchar y)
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

void OLED_GetFont(char ch, uchar buf[6])
{
    uchar i;
    for(i = 0; i < 6; i++)
    {
        buf[i] = 0x00;
    }

    switch(ch)
    {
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
        buf[0] = 0x00; buf[1] = 0x41; buf[2] = 0x7F; buf[3] = 0x41; buf[4] = 0x00; break;
    case 'L':
        buf[0] = 0x7F; buf[1] = 0x40; buf[2] = 0x40; buf[3] = 0x40; buf[4] = 0x40; break;
    case 'O':
        buf[0] = 0x3E; buf[1] = 0x41; buf[2] = 0x41; buf[3] = 0x41; buf[4] = 0x3E; break;
    case 'R':
        buf[0] = 0x7F; buf[1] = 0x09; buf[2] = 0x19; buf[3] = 0x29; buf[4] = 0x46; break;
    case 'S':
        buf[0] = 0x46; buf[1] = 0x49; buf[2] = 0x49; buf[3] = 0x49; buf[4] = 0x31; break;
    case 'T':
        buf[0] = 0x01; buf[1] = 0x01; buf[2] = 0x7F; buf[3] = 0x01; buf[4] = 0x01; break;
    case 'V':
        buf[0] = 0x1F; buf[1] = 0x20; buf[2] = 0x40; buf[3] = 0x20; buf[4] = 0x1F; break;
    case '0':
        buf[0] = 0x3E; buf[1] = 0x51; buf[2] = 0x49; buf[3] = 0x45; buf[4] = 0x3E; break;
    case '1':
        buf[0] = 0x00; buf[1] = 0x42; buf[2] = 0x7F; buf[3] = 0x40; buf[4] = 0x00; break;
    case '2':
        buf[0] = 0x42; buf[1] = 0x61; buf[2] = 0x51; buf[3] = 0x49; buf[4] = 0x46; break;
    case ':':
        buf[0] = 0x00; buf[1] = 0x36; buf[2] = 0x36; buf[3] = 0x00; buf[4] = 0x00; break;
    case '-':
        buf[0] = 0x08; buf[1] = 0x08; buf[2] = 0x08; buf[3] = 0x08; buf[4] = 0x08; break;
    default:
        break;
    }
}

void OLED_ShowChar(uchar x, uchar y, char ch)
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

void InitIO(void) 
{ 
    P0SEL &= ~0x02; // P0_1 GPIO
    P0DIR |= 0x02;  // P0_1 output

    P1SEL &= ~0x9C; // P1_2, P1_3, P1_4 and P1_7 GPIO
    P1DIR |= 0x9C;  // P1_2, P1_3, P1_4 and P1_7 output

    BEEP = 0;       // Buzzer off. P1_7 high = on, low = off.
    LED1 = 1;       // LED off
    LED2 = 0;       // LED on
    OLED_SCL = 1;
    OLED_SDA = 1;
}	

void main(void)	
{					  
    InitIO();
    OLED_Init();
    OLED_ShowString(0, 0, "AIR DETECT");
    OLED_ShowString(0, 2, "LED1:OK");
    OLED_ShowString(0, 4, "LED2:OK");

    while(1)
    {								    
        LED1 = !LED1;
        LED2 = !LED2;
        DelayMS(500); 
    }
}

