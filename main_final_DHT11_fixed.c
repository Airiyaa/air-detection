#include <ioCC2530.h>

typedef unsigned char uchar;
typedef unsigned int  uint;

#define BIT(n) ((uchar)(1U << (n)))

/* ======================== 硬件引脚定义 ======================== */
/* LED低电平点亮 */
#define LED1 P1_4
#define LED2 P0_1
#define LED3 P1_0
#define LED4 P1_1

#define LED_ON  0
#define LED_OFF 1

/* S5、S6为独立GPIO按键，按下为低电平 */
#define KEY_S5 P1_5
#define KEY_S6 P1_6

/* OLED软件I2C */
#define OLED_SDA  P1_3
#define OLED_SCL  P1_2
#define OLED_ADDR 0x78

/* DHT11/DHT22数据线。必须与开发板原理图一致。 */
#define DHT11_IO P2_0

/* 蜂鸣器：本开发板接P1.7，低电平关闭。 */
#define BUZZER_IO        P1_7
#define BUZZER_PIN_MASK  BIT(7)
#define BUZZER_OFF_LEVEL 0

/* ======================== 功能参数 ======================== */
#define MODE_RUN      0
#define MODE_BREATH1  1
#define MODE_BREATH2  2

#define KEY_MASK_S5   0x01
#define KEY_MASK_S6   0x02
#define KEY_MASK_BOTH (KEY_MASK_S5 | KEY_MASK_S6)

/* Timer1: 32 MHz / 128 = 250 kHz，每计数约4 us。
 * 计数0~249，共250个计数，约1 ms中断一次。
 */
#define TIMER1_PERIOD_TICKS 250U
#define TIMER1_COMPARE      249U

/* 软件PWM：10级，每级1 ms，一个PWM周期约10 ms，即约100 Hz。 */
#define PWM_STEPS 10

/* ======================== 全局状态 ======================== */
volatile uchar g_mode             = MODE_RUN;
volatile uchar g_pwmTick          = 0;
volatile uchar g_breathDuty       = 0;
volatile uchar g_breathDir        = 1;
volatile uchar g_marqueeIndex     = 0;
volatile uchar g_pendingKeyAction = 0;
volatile uint  g_msTicks          = 0;

static uchar g_temperatureInt = 0;
static uchar g_temperatureDec = 0;
static uchar g_humidityInt    = 0;
static uchar g_humidityDec    = 0;
static uchar g_dhtOk          = 0;
static uchar g_dhtError       = 0;
static uchar g_dhtFailCount   = 0;
static uchar g_dhtThreshold   = 0;  /* 成功解码时采用的脉宽阈值，可在Watch中查看 */
static uchar g_dhtModel       = 0;  /* 11表示DHT11，22表示DHT22/AM2302 */
static uchar g_dhtRaw[5]      = {0, 0, 0, 0, 0};
/* ERR4/ERR5发生时记录失败的数据位，范围0~39；0xFF表示尚未进入数据位。 */
static uchar g_dhtFailBit     = 0xFF;
/* 最近一次40位数据中，高电平脉宽的最小值和最大值，单位us。 */
static uchar g_dhtPulseMin    = 0;
static uchar g_dhtPulseMax    = 0;
static uchar g_dhtPulseWidth[40];

/* OLED显示字符串 */
static uchar textTitle[]   = "DHT11 OLED";
static uchar textTemp[]    = "TEMP:";
static uchar textHumi[]    = "HUMI:";
static uchar textMode[]    = "MODE:";
static uchar textRun[]     = "RUN ";
static uchar textLed1[]    = "LED1";
static uchar textLed2[]    = "LED2";
static uchar textErr[]     = "ERR ";
static uchar textOk[]      = "OK  ";
static uchar textSelf[]    = "SELF TEST";

/* ======================== 函数声明 ======================== */
void SystemClock32MHz(void);
void DelayUs(uint us);
void DelayMs(uint ms);
void IO_Init(void);
void Timer1_Init(void);
void DHT_Timer3_Init(void);
void LED_AllOff(void);
void Buzzer_Off(void);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowString(uchar x, uchar page, uchar *str);
void OLED_UpdateScreen(void);
void StartupSelfCheck(void);

/* ======================== 系统时钟与普通延时 ======================== */
void SystemClock32MHz(void)
{
    /*
     * 切换到外部32 MHz晶振。
     * CLKSPD[2:0]控制CPU时钟；TICKSPD[2:0]控制Timer1/3/4时钟。
     * 旧版只清除了CLKSPD，TICKSPD仍保持复位值001，即16 MHz，
     * 使DHT11的微秒延时扩大约一倍。这里把二者都设置为000。
     */
    CLKCONCMD &= (uchar)~0x40;
    while (CLKCONSTA & 0x40)
    {
        ;
    }

    /* TICKSPD = 000（32 MHz），CLKSPD = 000（32 MHz）。 */
    CLKCONCMD &= (uchar)~0x3F;

    /* 等待Timer时钟和CPU时钟都切换完成。 */
    while ((CLKCONSTA & 0x3F) != 0)
    {
        ;
    }
}

/* 该延时只用于OLED和启动自检，不用于DHT11关键采样时序。 */
void DelayUs(uint us)
{
    volatile uchar i;

    while (us--)
    {
        for (i = 0; i < 6; i++)
        {
            ;
        }
    }
}

void DelayMs(uint ms)
{
    while (ms--)
    {
        DelayUs(1000);
    }
}

/* ======================== GPIO初始化 ======================== */
void LED_AllOff(void)
{
    LED1 = LED_OFF;
    LED2 = LED_OFF;
    LED3 = LED_OFF;
    LED4 = LED_OFF;
}

void Buzzer_Off(void)
{
    /* P1.7设置为普通GPIO输出，并输出低电平关闭蜂鸣器。 */
    P1SEL &= (uchar)~BUZZER_PIN_MASK;
    P1DIR |= BUZZER_PIN_MASK;
    BUZZER_IO = BUZZER_OFF_LEVEL;
}

void IO_Init(void)
{
    /* P1.0~P1.7使用普通GPIO功能。 */
    P1SEL &= (uchar)~(BIT(0) | BIT(1) | BIT(2) | BIT(3) |
                      BIT(4) | BIT(5) | BIT(6) | BIT(7));

    /* LED和OLED为输出。 */
    P1DIR |= BIT(0) | BIT(1) | BIT(2) | BIT(3) | BIT(4);

    /* S5、S6为输入。 */
    P1DIR &= (uchar)~(BIT(5) | BIT(6));

    /* P1.5、P1.6启用上拉；Port1选择上拉方向。 */
    P1INP &= (uchar)~(BIT(3) | BIT(5) | BIT(6));
    P2INP &= (uchar)~BIT(6);

    /* LED2：P0.1普通GPIO输出。 */
    P0SEL &= (uchar)~BIT(1);
    P0DIR |= BIT(1);

    /* 开机立即关闭蜂鸣器，避免程序启动或复位时鸣叫。 */
    Buzzer_Off();

    /* DHT11：P2.0普通GPIO，启用上拉。 */
    P2SEL &= (uchar)~BIT(0);
    P2INP &= (uchar)~BIT(0);
    P2INP &= (uchar)~BIT(7);
    /* 空闲状态释放总线，由板载/外接上拉电阻保持高电平。 */
    DHT11_IO = 1;
    P2DIR &= (uchar)~BIT(0);

    OLED_SDA = 1;
    OLED_SCL = 1;
    LED_AllOff();
}

/* ======================== OLED驱动 ======================== */
static void OLED_Delay(void)
{
    DelayUs(4);
}

static void OLED_I2C_Start(void)
{
    OLED_SDA = 1;
    OLED_SCL = 1;
    OLED_Delay();
    OLED_SDA = 0;
    OLED_Delay();
    OLED_SCL = 0;
}

static void OLED_I2C_Stop(void)
{
    OLED_SDA = 0;
    OLED_Delay();
    OLED_SCL = 1;
    OLED_Delay();
    OLED_SDA = 1;
    OLED_Delay();
}

static void OLED_I2C_WriteByte(uchar dat)
{
    uchar i;

    for (i = 0; i < 8; i++)
    {
        OLED_SCL = 0;
        OLED_SDA = (dat & 0x80) ? 1 : 0;
        OLED_Delay();
        OLED_SCL = 1;
        OLED_Delay();
        dat <<= 1;
    }

    /* 第9个时钟用于ACK：临时把SDA切换成输入，避免和OLED争用总线。 */
    OLED_SCL = 0;
    OLED_SDA = 1;
    P1DIR &= (uchar)~BIT(3);
    OLED_Delay();
    OLED_SCL = 1;
    OLED_Delay();
    OLED_SCL = 0;
    P1DIR |= BIT(3);
    OLED_SDA = 1;
}

static void OLED_WriteCommand(uchar command)
{
    OLED_I2C_Start();
    OLED_I2C_WriteByte(OLED_ADDR);
    OLED_I2C_WriteByte(0x00);
    OLED_I2C_WriteByte(command);
    OLED_I2C_Stop();
}

static void OLED_BeginData(void)
{
    OLED_I2C_Start();
    OLED_I2C_WriteByte(OLED_ADDR);
    OLED_I2C_WriteByte(0x40);
}

static void OLED_EndData(void)
{
    OLED_I2C_Stop();
}

static void OLED_SetPos(uchar x, uchar page)
{
    OLED_WriteCommand((uchar)(0xB0 + page));
    OLED_WriteCommand((uchar)(((x & 0xF0) >> 4) | 0x10));
    OLED_WriteCommand((uchar)(x & 0x0F));
}

static void OLED_GetFont(char ch, uchar buf[6])
{
    uchar i;

    for (i = 0; i < 6; i++)
    {
        buf[i] = 0x00;
    }

    switch (ch)
    {
    case ' ': break;
    case '%': buf[0]=0x62; buf[1]=0x64; buf[2]=0x08; buf[3]=0x13; buf[4]=0x23; break;
    case ':': buf[0]=0x00; buf[1]=0x00; buf[2]=0x36; buf[3]=0x36; buf[4]=0x00; break;
    case '.': buf[0]=0x00; buf[1]=0x00; buf[2]=0x60; buf[3]=0x60; buf[4]=0x00; break;

    case '0': buf[0]=0x3E; buf[1]=0x51; buf[2]=0x49; buf[3]=0x45; buf[4]=0x3E; break;
    case '1': buf[0]=0x00; buf[1]=0x42; buf[2]=0x7F; buf[3]=0x40; buf[4]=0x00; break;
    case '2': buf[0]=0x42; buf[1]=0x61; buf[2]=0x51; buf[3]=0x49; buf[4]=0x46; break;
    case '3': buf[0]=0x21; buf[1]=0x41; buf[2]=0x45; buf[3]=0x4B; buf[4]=0x31; break;
    case '4': buf[0]=0x18; buf[1]=0x14; buf[2]=0x12; buf[3]=0x7F; buf[4]=0x10; break;
    case '5': buf[0]=0x27; buf[1]=0x45; buf[2]=0x45; buf[3]=0x45; buf[4]=0x39; break;
    case '6': buf[0]=0x3C; buf[1]=0x4A; buf[2]=0x49; buf[3]=0x49; buf[4]=0x30; break;
    case '7': buf[0]=0x01; buf[1]=0x71; buf[2]=0x09; buf[3]=0x05; buf[4]=0x03; break;
    case '8': buf[0]=0x36; buf[1]=0x49; buf[2]=0x49; buf[3]=0x49; buf[4]=0x36; break;
    case '9': buf[0]=0x06; buf[1]=0x49; buf[2]=0x49; buf[3]=0x29; buf[4]=0x1E; break;

    case 'A': buf[0]=0x7C; buf[1]=0x12; buf[2]=0x11; buf[3]=0x12; buf[4]=0x7C; break;
    case 'C': buf[0]=0x3E; buf[1]=0x41; buf[2]=0x41; buf[3]=0x41; buf[4]=0x22; break;
    case 'D': buf[0]=0x7F; buf[1]=0x41; buf[2]=0x41; buf[3]=0x22; buf[4]=0x1C; break;
    case 'E': buf[0]=0x7F; buf[1]=0x49; buf[2]=0x49; buf[3]=0x49; buf[4]=0x41; break;
    case 'F': buf[0]=0x7F; buf[1]=0x09; buf[2]=0x09; buf[3]=0x09; buf[4]=0x01; break;
    case 'H': buf[0]=0x7F; buf[1]=0x08; buf[2]=0x08; buf[3]=0x08; buf[4]=0x7F; break;
    case 'I': buf[0]=0x00; buf[1]=0x41; buf[2]=0x7F; buf[3]=0x41; buf[4]=0x00; break;
    case 'K': buf[0]=0x7F; buf[1]=0x08; buf[2]=0x14; buf[3]=0x22; buf[4]=0x41; break;
    case 'L': buf[0]=0x7F; buf[1]=0x40; buf[2]=0x40; buf[3]=0x40; buf[4]=0x40; break;
    case 'M': buf[0]=0x7F; buf[1]=0x02; buf[2]=0x0C; buf[3]=0x02; buf[4]=0x7F; break;
    case 'N': buf[0]=0x7F; buf[1]=0x04; buf[2]=0x08; buf[3]=0x10; buf[4]=0x7F; break;
    case 'O': buf[0]=0x3E; buf[1]=0x41; buf[2]=0x41; buf[3]=0x41; buf[4]=0x3E; break;
    case 'P': buf[0]=0x7F; buf[1]=0x09; buf[2]=0x09; buf[3]=0x09; buf[4]=0x06; break;
    case 'R': buf[0]=0x7F; buf[1]=0x09; buf[2]=0x19; buf[3]=0x29; buf[4]=0x46; break;
    case 'S': buf[0]=0x46; buf[1]=0x49; buf[2]=0x49; buf[3]=0x49; buf[4]=0x31; break;
    case 'T': buf[0]=0x01; buf[1]=0x01; buf[2]=0x7F; buf[3]=0x01; buf[4]=0x01; break;
    case 'U': buf[0]=0x3F; buf[1]=0x40; buf[2]=0x40; buf[3]=0x40; buf[4]=0x3F; break;
    case 'Y': buf[0]=0x07; buf[1]=0x08; buf[2]=0x70; buf[3]=0x08; buf[4]=0x07; break;

    default:
        buf[0]=0x02; buf[1]=0x01; buf[2]=0x51; buf[3]=0x09; buf[4]=0x06;
        break;
    }
}

static void OLED_ShowChar(uchar x, uchar page, char ch)
{
    uchar i;
    uchar font[6];

    OLED_GetFont(ch, font);
    OLED_SetPos(x, page);
    OLED_BeginData();
    for (i = 0; i < 6; i++)
    {
        OLED_I2C_WriteByte(font[i]);
    }
    OLED_EndData();
}

void OLED_ShowString(uchar x, uchar page, uchar *str)
{
    while (*str != 0)
    {
        OLED_ShowChar(x, page, (char)*str);
        x += 6;

        if (x > 122)
        {
            x = 0;
            page++;
            if (page >= 8)
            {
                return;
            }
        }

        str++;
    }
}

static void OLED_ShowNum2(uchar x, uchar page, uchar num)
{
    OLED_ShowChar(x,     page, (char)((num / 10) + '0'));
    OLED_ShowChar(x + 6, page, (char)((num % 10) + '0'));
}

static void OLED_ShowFixed1(uchar x, uchar page, uchar integerPart,
                            uchar decimalPart, char unit)
{
    OLED_ShowNum2(x, page, integerPart);
    OLED_ShowChar(x + 12, page, '.');
    OLED_ShowChar(x + 18, page, (char)((decimalPart % 10) + '0'));
    OLED_ShowChar(x + 24, page, unit);
}

static void OLED_ClearPage(uchar page)
{
    uint col;

    OLED_SetPos(0, page);
    OLED_BeginData();
    for (col = 0; col < 128; col++)
    {
        OLED_I2C_WriteByte(0x00);
    }
    OLED_EndData();
}

void OLED_Clear(void)
{
    uchar page;

    for (page = 0; page < 8; page++)
    {
        OLED_ClearPage(page);
    }
}

void OLED_Init(void)
{
    DelayMs(50);

    OLED_WriteCommand(0xAE);
    OLED_WriteCommand(0x00);
    OLED_WriteCommand(0x10);
    OLED_WriteCommand(0x40);
    OLED_WriteCommand(0xB0);
    OLED_WriteCommand(0x81);
    OLED_WriteCommand(0xFF);
    OLED_WriteCommand(0xA1);
    OLED_WriteCommand(0xA6);
    OLED_WriteCommand(0xA8);
    OLED_WriteCommand(0x3F);
    OLED_WriteCommand(0xC8);
    OLED_WriteCommand(0xD3);
    OLED_WriteCommand(0x00);
    OLED_WriteCommand(0xD5);
    OLED_WriteCommand(0x80);
    OLED_WriteCommand(0xD9);
    OLED_WriteCommand(0xF1);
    OLED_WriteCommand(0xDA);
    OLED_WriteCommand(0x12);
    OLED_WriteCommand(0xDB);
    OLED_WriteCommand(0x30);
    OLED_WriteCommand(0x8D);
    OLED_WriteCommand(0x14);
    OLED_WriteCommand(0xAF);

    OLED_Clear();
}

/* ======================== LED模式控制 ======================== */
static void ApplyLedOutput(void)
{
    /* 本程序不使用蜂鸣器，始终保持关闭。 */
    BUZZER_IO = BUZZER_OFF_LEVEL;
    if (g_mode == MODE_BREATH1)
    {
        LED1 = (g_pwmTick < g_breathDuty) ? LED_ON : LED_OFF;
        LED2 = LED_OFF;
        LED3 = LED_OFF;
        LED4 = LED_OFF;
    }
    else if (g_mode == MODE_BREATH2)
    {
        LED1 = LED_OFF;
        LED2 = (g_pwmTick < g_breathDuty) ? LED_ON : LED_OFF;
        LED3 = LED_OFF;
        LED4 = LED_OFF;
    }
    else
    {
        LED1 = (g_marqueeIndex == 0) ? LED_ON : LED_OFF;
        LED2 = (g_marqueeIndex == 1) ? LED_ON : LED_OFF;
        LED3 = (g_marqueeIndex == 2) ? LED_ON : LED_OFF;
        LED4 = (g_marqueeIndex == 3) ? LED_ON : LED_OFF;
    }
}

static void SetMode(uchar newMode)
{
    uchar oldEA;

    oldEA = EA;
    EA = 0;

    g_mode = newMode;
    g_pwmTick = 0;

    if (newMode == MODE_RUN)
    {
        g_marqueeIndex = 0;
    }
    else
    {
        g_breathDuty = 0;
        g_breathDir = 1;
    }

    ApplyLedOutput();
    EA = oldEA;
}

/* ======================== 按键状态机 ======================== */
static uchar ReadKeyRawMask(void)
{
    uchar mask;

    mask = 0;

    if (KEY_S5 == 0)
    {
        mask |= KEY_MASK_S5;
    }

    if (KEY_S6 == 0)
    {
        mask |= KEY_MASK_S6;
    }

    return mask;
}

/* 每10 ms调用一次。
 * 只有所有按键稳定释放后，才生成一次按键动作。
 * 双键功能要求S5和S6曾经稳定地同时处于按下状态。
 */
static void ScanKeysOnRelease(void)
{
    static uchar lastRawMask = 0;
    static uchar stableMask = 0;
    static uchar sameCount = 0;
    static uchar keySession = 0;
    static uchar keySeenMask = 0;
    static uchar bothSeen = 0;

    uchar rawMask;

    rawMask = ReadKeyRawMask();

    if (rawMask != lastRawMask)
    {
        lastRawMask = rawMask;
        sameCount = 0;
        return;
    }

    /* 连续约30 ms相同才认为状态稳定。 */
    if (sameCount < 3)
    {
        sameCount++;
        return;
    }

    if (stableMask == rawMask)
    {
        return;
    }

    stableMask = rawMask;

    if (stableMask != 0)
    {
        keySession = 1;
        keySeenMask |= stableMask;

        if (stableMask == KEY_MASK_BOTH)
        {
            bothSeen = 1;
        }
    }
    else if (keySession)
    {
        if (g_pendingKeyAction == 0)
        {
            if (bothSeen)
            {
                g_pendingKeyAction = KEY_MASK_BOTH;
            }
            else if (keySeenMask == KEY_MASK_S5)
            {
                g_pendingKeyAction = KEY_MASK_S5;
            }
            else if (keySeenMask == KEY_MASK_S6)
            {
                g_pendingKeyAction = KEY_MASK_S6;
            }
        }

        keySession = 0;
        keySeenMask = 0;
        bothSeen = 0;
    }
}

static uchar FetchPendingKeyAction(void)
{
    uchar oldEA;
    uchar action;

    oldEA = EA;
    EA = 0;
    action = g_pendingKeyAction;
    g_pendingKeyAction = 0;
    EA = oldEA;

    return action;
}

/* ======================== Timer1：1 ms系统节拍 ======================== */
void Timer1_Init(void)
{
    T1CTL = 0x00;

    T1CC0L = (uchar)(TIMER1_COMPARE & 0x00FFU);
    T1CC0H = (uchar)((TIMER1_COMPARE >> 8) & 0x00FFU);

    /* 通道0比较模式，并允许通道0中断。 */
    T1CCTL0 = 0x44;

    T1STAT = 0x00;
    IRCON &= (uchar)~0x02;

    /* Timer1总中断使能。 */
    IEN1 |= 0x02;

    /* /128分频，Modulo模式。 */
    T1CTL = 0x0E;
    EA = 1;
}

#pragma vector = T1_VECTOR
__interrupt void Timer1_ISR(void)
{
    static uchar keyDivider = 0;
    static uchar breathDivider = 0;
    static uint marqueeDivider = 0;

    /* 清除Timer1通道0标志和Timer1总中断标志。 */
    T1STAT &= (uchar)~0x01;
    IRCON &= (uchar)~0x02;

    g_msTicks++;

    /* 软件PWM约100 Hz。 */
    g_pwmTick++;
    if (g_pwmTick >= PWM_STEPS)
    {
        g_pwmTick = 0;
    }

    /* 每10 ms扫描一次按键。 */
    keyDivider++;
    if (keyDivider >= 10)
    {
        keyDivider = 0;
        ScanKeysOnRelease();
    }

    /* 每35 ms改变一级亮度，形成较平滑的呼吸效果。 */
    breathDivider++;
    if (breathDivider >= 35)
    {
        breathDivider = 0;

        if ((g_mode == MODE_BREATH1) || (g_mode == MODE_BREATH2))
        {
            if (g_breathDir)
            {
                if (g_breathDuty < PWM_STEPS)
                {
                    g_breathDuty++;
                }
                else
                {
                    g_breathDir = 0;
                }
            }
            else
            {
                if (g_breathDuty > 0)
                {
                    g_breathDuty--;
                }
                else
                {
                    g_breathDir = 1;
                }
            }
        }
    }

    /* 跑马灯每200 ms移动一次。 */
    marqueeDivider++;
    if (marqueeDivider >= 200)
    {
        marqueeDivider = 0;

        if (g_mode == MODE_RUN)
        {
            g_marqueeIndex++;
            if (g_marqueeIndex >= 4)
            {
                g_marqueeIndex = 0;
            }
        }
    }

    ApplyLedOutput();
}

/* ======================== 安全读取系统毫秒计数 ======================== */
static uint GetMsTicksAtomic(void)
{
    uchar oldEA;
    uint ticks;

    oldEA = EA;
    EA = 0;
    ticks = g_msTicks;
    EA = oldEA;

    return ticks;
}

static void WaitMsByTick(uint ms)
{
    uint start;

    start = GetMsTicksAtomic();
    while ((uint)(GetMsTicksAtomic() - start) < ms)
    {
        ;
    }
}

/* ======================== DHT11/DHT22温湿度采集 ======================== */
/*
 * 使用Timer3专门完成DHT通信计时，不再借用1 ms周期的Timer1。
 * 系统TICKSPD为32 MHz，Timer3选择/32分频后正好是1 MHz：
 * T3CNT每增加1，时间经过1 us。
 *
 * 这样可以直接测量每一位高电平脉宽：
 * 逻辑0通常约26~28 us，逻辑1通常约70 us。
 */
#define DHT_RESPONSE_TIMEOUT_US  180U
#define DHT_BIT_LOW_TIMEOUT_US   120U
#define DHT_BIT_HIGH_TIMEOUT_US  120U
#define DHT_THRESHOLD_MIN_US      35U
#define DHT_THRESHOLD_MAX_US      60U

void DHT_Timer3_Init(void)
{
    /* 停止Timer3。 */
    T3CTL = 0x00;

    /*
     * IV=101：TICKSPD/32，即32 MHz/32=1 MHz。
     * CLR=1：清零计数器；MODE=00：自由运行；不使能中断。
     */
    T3CTL = 0xA4;

    /* IV=101，START=1，OVFIM=0，MODE=00。 */
    T3CTL = 0xB0;
}

static uchar DHT_Timer3Elapsed(uchar start)
{
    /* uchar减法自然按256回绕，Timer3自由运行时可直接使用。 */
    return (uchar)(T3CNT - start);
}

static void DHT_DelayUs(uchar us)
{
    uchar start;

    start = T3CNT;
    while (DHT_Timer3Elapsed(start) < us)
    {
        ;
    }
}

static uchar DHT_WaitForLevel(uchar level, uchar timeoutUs)
{
    uchar start;

    start = T3CNT;
    while (DHT11_IO != level)
    {
        if (DHT_Timer3Elapsed(start) >= timeoutUs)
        {
            return 0;
        }
    }

    return 1;
}

static uchar DHT_MeasureHighPulse(uchar *widthUs)
{
    uchar start;
    uchar elapsed;

    start = T3CNT;

    while (DHT11_IO != 0)
    {
        elapsed = DHT_Timer3Elapsed(start);
        if (elapsed >= DHT_BIT_HIGH_TIMEOUT_US)
        {
            return 0;
        }
    }

    *widthUs = DHT_Timer3Elapsed(start);
    return 1;
}

static void DHT_DecodePulses(uchar thresholdUs, uchar dataBuf[5])
{
    uchar i;
    uchar byteIndex;

    for (i = 0; i < 5U; i++)
    {
        dataBuf[i] = 0;
    }

    for (i = 0; i < 40U; i++)
    {
        byteIndex = (uchar)(i >> 3);
        dataBuf[byteIndex] <<= 1;

        if (g_dhtPulseWidth[i] > thresholdUs)
        {
            dataBuf[byteIndex] |= 0x01U;
        }
    }
}

static uchar DHT_ChecksumOk(const uchar dataBuf[5])
{
    uchar checksum;

    checksum = (uchar)(dataBuf[0] + dataBuf[1] +
                       dataBuf[2] + dataBuf[3]);

    return (checksum == dataBuf[4]) ? 1U : 0U;
}

static uchar DHT_DataReasonable(const uchar dataBuf[5])
{
    uint rawHumidity;
    uint rawTemperature;

    /* DHT11格式：四个数据字节分别为湿度整数/小数、温度整数/小数。 */
    if ((dataBuf[0] <= 100U) &&
        (dataBuf[1] <= 9U) &&
        (dataBuf[2] <= 80U) &&
        (dataBuf[3] <= 9U))
    {
        return 1;
    }

    /* 同时允许DHT22/AM2302格式，方便板上器件批次不同。 */
    rawHumidity = ((uint)dataBuf[0] << 8) | dataBuf[1];
    rawTemperature = ((uint)(dataBuf[2] & 0x7FU) << 8) | dataBuf[3];

    if (((dataBuf[2] & 0x80U) == 0U) &&
        (rawHumidity <= 1000U) &&
        (rawTemperature <= 800U))
    {
        return 1;
    }

    return 0;
}

static uchar DHT_ParseData(const uchar dataBuf[5],
                           uchar *temperatureInt,
                           uchar *temperatureDec,
                           uchar *humidityInt,
                           uchar *humidityDec)
{
    uint rawHumidity;
    uint rawTemperature;
    uchar i;

    if ((dataBuf[0] <= 100U) &&
        (dataBuf[1] <= 9U) &&
        (dataBuf[2] <= 80U) &&
        (dataBuf[3] <= 9U))
    {
        *humidityInt = dataBuf[0];
        *humidityDec = dataBuf[1];
        *temperatureInt = dataBuf[2];
        *temperatureDec = dataBuf[3];
        g_dhtModel = 11U;
    }
    else
    {
        rawHumidity = ((uint)dataBuf[0] << 8) | dataBuf[1];
        rawTemperature = ((uint)(dataBuf[2] & 0x7FU) << 8) | dataBuf[3];

        if (((dataBuf[2] & 0x80U) != 0U) ||
            (rawHumidity > 1000U) ||
            (rawTemperature > 800U))
        {
            return 0;
        }

        *humidityInt = (uchar)(rawHumidity / 10U);
        *humidityDec = (uchar)(rawHumidity % 10U);
        *temperatureInt = (uchar)(rawTemperature / 10U);
        *temperatureDec = (uchar)(rawTemperature % 10U);
        g_dhtModel = 22U;
    }

    for (i = 0; i < 5U; i++)
    {
        g_dhtRaw[i] = dataBuf[i];
    }

    return 1;
}

static uchar DHT_FindValidThreshold(uchar dataBuf[5])
{
    uchar threshold;

    /*
     * 不把0/1分界写死。依次尝试35~60 us，只接受同时满足
     * 校验和和数据范围的结果，可兼容不同批次及上升沿速度差异。
     */
    for (threshold = DHT_THRESHOLD_MIN_US;
         threshold <= DHT_THRESHOLD_MAX_US;
         threshold++)
    {
        DHT_DecodePulses(threshold, dataBuf);

        if (DHT_ChecksumOk(dataBuf) && DHT_DataReasonable(dataBuf))
        {
            g_dhtThreshold = threshold;
            return 1;
        }
    }

    return 0;
}

static uchar DHT_Read(uchar *temperatureInt,
                      uchar *temperatureDec,
                      uchar *humidityInt,
                      uchar *humidityDec)
{
    uchar dataBuf[5];
    uchar pulseIndex;
    uchar pulseWidth;
    uchar oldEA;
    uchar readOk;

    g_dhtError = 0;
    g_dhtThreshold = 0;
    g_dhtModel = 0;
    g_dhtFailBit = 0xFF;
    g_dhtPulseMin = 0xFF;
    g_dhtPulseMax = 0;
    readOk = 0;

    /* 主机启动：P2.0输出低电平至少18 ms。 */
    P2SEL &= (uchar)~BIT(0);
    P2DIR |= BIT(0);
    DHT11_IO = 0;
    WaitMsByTick(20U);

    /* DHT的关键通信阶段关闭全局中断，避免脉宽测量被打断。 */
    oldEA = EA;
    EA = 0;

    /* 释放总线，原理图中的R18 10k上拉会把P2.0拉高。 */
    DHT11_IO = 1;
    P2DIR &= (uchar)~BIT(0);
    DHT_DelayUs(30U);

    /* 传感器响应：约80 us低、约80 us高，随后进入第一个数据位低电平。 */
    if (!DHT_WaitForLevel(0, DHT_RESPONSE_TIMEOUT_US))
    {
        g_dhtError = 1;
        goto DHT_EXIT;
    }

    if (!DHT_WaitForLevel(1, DHT_RESPONSE_TIMEOUT_US))
    {
        g_dhtError = 2;
        goto DHT_EXIT;
    }

    if (!DHT_WaitForLevel(0, DHT_RESPONSE_TIMEOUT_US))
    {
        g_dhtError = 3;
        goto DHT_EXIT;
    }

    /* 逐位测量40个高电平脉宽。 */
    for (pulseIndex = 0; pulseIndex < 40U; pulseIndex++)
    {
        g_dhtFailBit = pulseIndex;

        /* 每位先是约50 us低电平，等待其上升沿。 */
        if (!DHT_WaitForLevel(1, DHT_BIT_LOW_TIMEOUT_US))
        {
            g_dhtError = 4;
            goto DHT_EXIT;
        }

        /* 从上升沿开始测量，直到下降沿。 */
        if (!DHT_MeasureHighPulse(&pulseWidth))
        {
            g_dhtError = 5;
            goto DHT_EXIT;
        }

        g_dhtPulseWidth[pulseIndex] = pulseWidth;

        if (pulseWidth < g_dhtPulseMin)
        {
            g_dhtPulseMin = pulseWidth;
        }

        if (pulseWidth > g_dhtPulseMax)
        {
            g_dhtPulseMax = pulseWidth;
        }
    }

    if (!DHT_FindValidThreshold(dataBuf))
    {
        /* 保存以50 us为阈值解码的原始字节，便于在Watch中检查。 */
        DHT_DecodePulses(50U, dataBuf);
        for (pulseIndex = 0; pulseIndex < 5U; pulseIndex++)
        {
            g_dhtRaw[pulseIndex] = dataBuf[pulseIndex];
        }

        g_dhtError = 6;
        goto DHT_EXIT;
    }

    if (!DHT_ParseData(dataBuf,
                       temperatureInt,
                       temperatureDec,
                       humidityInt,
                       humidityDec))
    {
        g_dhtError = 7;
        goto DHT_EXIT;
    }

    readOk = 1;

DHT_EXIT:
    /* 保持P2.0为输入，由板载R18上拉到3.3V。 */
    DHT11_IO = 1;
    P2DIR &= (uchar)~BIT(0);
    EA = oldEA;

    if (readOk)
    {
        g_dhtError = 0;
        g_dhtFailBit = 0xFF;
    }

    return readOk;
}

/*
 * 读取并保存结果。
 * 偶发一次通信失败时保留上一次有效值；连续失败3次才显示ERR，
 * 防止OLED数值在正常工作时因偶发干扰来回闪烁。
 */
static void DHT11_SampleAndStore(void)
{
    uchar ok;

    ok = DHT_Read(&g_temperatureInt,
                  &g_temperatureDec,
                  &g_humidityInt,
                  &g_humidityDec);

    if (ok)
    {
        g_dhtOk = 1;
        g_dhtFailCount = 0;
    }
    else
    {
        if (g_dhtFailCount < 255U)
        {
            g_dhtFailCount++;
        }

        if (g_dhtFailCount >= 3U)
        {
            g_dhtOk = 0;
        }
    }
}

/* ======================== OLED界面 ======================== */
static void OLED_ShowDhtError(uchar x, uchar page)
{
    OLED_ShowString(x, page, textErr);

    /* 显示错误阶段，例如ERR1、ERR6。 */
    if (g_dhtError <= 9U)
    {
        OLED_ShowChar((uchar)(x + 18U),
                      page,
                      (char)('0' + g_dhtError));
    }

    /* ERR4/ERR5后追加失败位编号，例如ERR5:12。 */
    if (((g_dhtError == 4U) || (g_dhtError == 5U)) &&
        (g_dhtFailBit <= 39U))
    {
        OLED_ShowChar((uchar)(x + 24U), page, ':');
        OLED_ShowNum2((uchar)(x + 30U), page, g_dhtFailBit);
    }
}

void OLED_UpdateScreen(void)
{
    /* 只清除会变化的页面，减少闪烁。 */
    OLED_ClearPage(2);
    OLED_ClearPage(3);
    OLED_ClearPage(5);

    OLED_ShowString(0, 0, textTitle);

    OLED_ShowString(0, 2, textTemp);
    if (g_dhtOk)
    {
        OLED_ShowFixed1(36, 2,
                        g_temperatureInt,
                        g_temperatureDec,
                        'C');
    }
    else
    {
        OLED_ShowDhtError(36, 2);
    }

    OLED_ShowString(0, 3, textHumi);
    if (g_dhtOk)
    {
        OLED_ShowFixed1(36, 3,
                        g_humidityInt,
                        g_humidityDec,
                        '%');
    }
    else
    {
        OLED_ShowDhtError(36, 3);
    }

    OLED_ShowString(0, 5, textMode);
    if (g_mode == MODE_RUN)
    {
        OLED_ShowString(36, 5, textRun);
    }
    else if (g_mode == MODE_BREATH1)
    {
        OLED_ShowString(36, 5, textLed1);
    }
    else
    {
        OLED_ShowString(36, 5, textLed2);
    }
}

void StartupSelfCheck(void)
{
    OLED_Clear();
    OLED_ShowString(0, 0, textSelf);
    OLED_ShowString(0, 2, textOk);

    LED1 = LED_ON;
    DelayMs(150);
    LED1 = LED_OFF;

    LED2 = LED_ON;
    DelayMs(150);
    LED2 = LED_OFF;

    LED3 = LED_ON;
    DelayMs(150);
    LED3 = LED_OFF;

    LED4 = LED_ON;
    DelayMs(150);
    LED4 = LED_OFF;
}

/* ======================== 主程序 ======================== */
void main(void)
{
    uint lastSampleTick;
    uint nowTick;
    uchar action;

    SystemClock32MHz();
    IO_Init();
    Buzzer_Off();
    OLED_Init();
    StartupSelfCheck();
    Timer1_Init();
    DHT_Timer3_Init();

    SetMode(MODE_RUN);
    g_dhtOk = 0;
    OLED_Clear();

    /*
     * DHT系列传感器上电后先等待稳定，再发送启动信号。
     * 首次读取完成后再刷新主界面，避免开机先显示一个误导性的ERR。
     */
    WaitMsByTick(2000U);
    DHT11_SampleAndStore();
    OLED_UpdateScreen();

    lastSampleTick = GetMsTicksAtomic();

    while (1)
    {
        /* 按键动作只会在所有按键释放后产生。 */
        action = FetchPendingKeyAction();

        if (action == KEY_MASK_BOTH)
        {
            SetMode(MODE_RUN);
            OLED_UpdateScreen();
        }
        else if (action == KEY_MASK_S5)
        {
            SetMode(MODE_BREATH1);
            OLED_UpdateScreen();
        }
        else if (action == KEY_MASK_S6)
        {
            SetMode(MODE_BREATH2);
            OLED_UpdateScreen();
        }

        /* 每2.5秒读取一次，兼容DHT11和DHT22/AM2302。 */
        nowTick = GetMsTicksAtomic();
        if ((uint)(nowTick - lastSampleTick) >= 2500U)
        {
            lastSampleTick = nowTick;

            DHT11_SampleAndStore();
            OLED_UpdateScreen();
        }
    }
}
