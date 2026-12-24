#ifndef APP_HEADER_H
#define APP_HEADER_H

#include "flash_layout.h"
#include <stdint.h>

typedef struct
{
    uint32_t magic;
    uint32_t size;
    uint32_t crc;
    uint32_t version;
    uint32_t reserved[4];
} app_header_t;

#endif