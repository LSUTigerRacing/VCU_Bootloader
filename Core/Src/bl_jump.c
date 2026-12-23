#include "bl_jump.h"
#include "main.h"
#include "flash_layout.h"

extern UART_HandleTypeDef huart2;

/* Load MSP and branch in one step, so no stack access happens in between */
static void __attribute__((noreturn)) StartApplication(uint32_t sp, uint32_t pc)
{
  __asm volatile (
    "msr msp, %0 \n"
    "bx  %1      \n"
    :
    : "r" (sp), "r" (pc)
  );
  __builtin_unreachable();
}

void JumpToApplication(void)
{
  uint32_t appStack = *(volatile uint32_t *)APP_START_ADDR;          /* initial stack pointer */
  uint32_t appReset = *(volatile uint32_t *)(APP_START_ADDR + 4U);   /* reset handler address */

  /* Basic check: the stack pointer must point into RAM, so an empty flash is rejected.
     Parts 2 and 3 of the series add proper validation. */
  if ((appStack & 0x2FFE0000U) != 0x20000000U)
  {
    return;   /* no valid application, stay in the bootloader */
  }

  HAL_UART_DeInit(&huart2);   /* release the peripheral used for logging */

  __disable_irq();

  /* Stop SysTick and clear a pending SysTick interrupt */
  SysTick->CTRL = 0;
  SysTick->LOAD = 0;
  SysTick->VAL  = 0;
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;

  /* Disable and clear every NVIC interrupt */
  for (uint32_t i = 0; i < 8U; i++)
  {
    NVIC->ICER[i] = 0xFFFFFFFFU;
    NVIC->ICPR[i] = 0xFFFFFFFFU;
  }

  StartApplication(appStack, appReset);
}