#include "stm32f10x_it.h"
#include "bsp_usart.h"
#include "esp8266.h"

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
  while (1)
  {
  }
}

void MemManage_Handler(void)
{
  while (1)
  {
  }
}

void BusFault_Handler(void)
{
  while (1)
  {
  }
}

void UsageFault_Handler(void)
{
  while (1)
  {
  }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
}

void UART4_IRQHandler(void)
{
  Gateway_UART4_IRQHandler();
}

void USART2_IRQHandler(void)
{
  ESP8266_IRQHandler();
}
