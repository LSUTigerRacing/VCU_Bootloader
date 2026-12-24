#include "flash_layout.h"
#include "main.h"
#include "app_ota.h"

#define OTA_FLAG_START  1U

void enable_ota_request(void) {
    *(volatile uint32_t*) OTA_MAGIC_ADDR = OTA_FLAG_START;

    __DSB();
    NVIC_SystemReset();
}