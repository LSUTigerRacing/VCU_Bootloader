
#ifndef FLASH_LAYOUT_H
#define FLASH_LAYOUT_H

#define BL_START_ADDR      0x08020000UL   /* bootloader, 128 KB */
#define APP_HEADER_ADDR    0x08030000UL   /* application header, 128 KB */
#define APP_START_ADDR     0x08040000UL   /* application, 768 KB */

#endif /* FLASH_LAYOUT_H */