#include "main.h"
#include "bl_jump.h"
#include "flash_layout.h"
#include "app_header.h"
#include "stm32h7xx_hal_crc.h"
#include "stm32h7xx_hal_rcc.h"

#define APP_MAGIC 0xDEADBEEF

extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern CRC_HandleTypeDef hcrc;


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

static int is_valid_sp(uint32_t sp) {
  if ((sp & 0x7U) != 0U) return 0;

  return ((sp > DTCMRAM_START && sp <= DTCMRAM_END) || (sp > AXISRAM_START && sp <= AXISRAM_END));
}

void JumpToApplication(void)
{
  uint32_t appStack;          /* initial stack pointer */
  uint32_t appReset;

  appStack = *(volatile uint32_t*) APP_START_ADDR;
  appReset = *(volatile uint32_t*) (APP_START_ADDR + 4U);

  HAL_UART_DeInit(&huart2);
  HAL_UART_DeInit(&huart3);
  HAL_CRC_DeInit(&hcrc);

  HAL_RCC_DeInit();
  HAL_DeInit();

  __disable_irq();

  SysTick->CTRL = 0;
  SysTick->LOAD = 0;
  SysTick->VAL  = 0;
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;

  for (uint32_t i = 0; i < 8U; i++)
  {
    NVIC->ICER[i] = 0xFFFFFFFFU;
    NVIC->ICPR[i] = 0xFFFFFFFFU;
  }

  if (SCB->CCR & SCB_CCR_IC_Msk)
  {
    SCB_DisableICache();
  }
  if (SCB->CCR & SCB_CCR_DC_Msk)
  {
    SCB_DisableDCache();
  }

  SCB->VTOR = APP_START_ADDR;
  __DSB();
  __ISB();
  __enable_irq();

  StartApplication(appStack, appReset);
}

int bootloader_is_app_valid(void)
{
  uint32_t appStack;
  uint32_t appReset;

	uint32_t HDR_ADDR = APP_HEADER_ADDR;

  const app_header_t *app_hdr = (const app_header_t *)HDR_ADDR;


  appStack = *(volatile uint32_t*) APP_START_ADDR;
  appReset = *(volatile uint32_t*) (APP_START_ADDR + 4U);

  if (app_hdr->magic != APP_MAGIC) return 1;

  if ((app_hdr->size == 0U) || (app_hdr->size > APP_MAX_SIZE)) return 2;

  if (!is_valid_sp(appStack)) return 3;

  if ((appReset < APP_START_ADDR) || (appReset >= FLASH_END_ADDR) || ((appReset & 0x1U) == 0U)) return 4;

  uint32_t calc_crc = ~HAL_CRC_Calculate(&hcrc, (uint32_t*) APP_START_ADDR, app_hdr->size);
  if (calc_crc != app_hdr->crc) return 5;

  return 0;   // VALID
}