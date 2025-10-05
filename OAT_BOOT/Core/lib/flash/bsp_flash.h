#ifndef __BSP_FLASH_H
#define __BSP_FLASH_H

#define FLASH_PAGE_SIZE 0x4000  // 16KB
#define APP_START_ADDRESS 0x08004000

#include "stm32f4xx_hal.h"

void bsp_FLASHWrite(uint32_t address, uint8_t *data, uint16_t len);
void bsp_FLASHRead(uint32_t address, uint8_t *data, uint16_t len);
void bsp_FlashErase(void);

uint8_t bsp_FLASHCheckSum(uint32_t address, uint16_t len);

#endif /* __BSP_FLASH_H */
