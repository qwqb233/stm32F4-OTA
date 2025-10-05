#include "bsp_flash.h"
#include "main.h"
// #include "stm32f4xx_hal_flash_ex.h"

void bsp_FLASHWrite(uint32_t address, uint8_t *data, uint16_t len)
{
    HAL_FLASH_Unlock();
    for (int i = 0; i < len; i++)
    {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address + i * 4, data[i]);
    }
    HAL_FLASH_Lock();
}

void bsp_FLASHRead(uint32_t address, uint8_t *data, uint16_t len)
{
    for (int i = 0; i < len; i++)
    {
        data[i] = *(__IO uint32_t*)(address + i * 4);
    }
}

// 干掉APP
/*
* @description: 擦除APP区域
* @return {*}
*/
void bsp_FlashErase(void)
{
    HAL_FLASH_Unlock();
    FLASH_EraseInitTypeDef erase;
    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    erase.Sector = FLASH_SECTOR_1;
    // 擦除11个扇区，F407是12个扇区，0-11，扇区0是bootloader
    erase.NbSectors = 11;
    uint32_t SectorError = 0;
    HAL_FLASHEx_Erase(&erase, &SectorError);
    HAL_FLASH_Lock();
}

uint8_t bsp_FLASHCheckSum(uint32_t address, uint16_t len)
{
    uint8_t checksum = 0;
    for (int i = 0; i < len; i++)
    {
        checksum += *(__IO uint8_t*)(address + i);
    }
    return checksum;
}
