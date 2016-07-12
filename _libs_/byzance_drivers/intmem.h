#ifndef INTMEM_H
#define INTMEM_H

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKIT)  || defined(TARGET_BYZANCE_BUSKIT)

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

#if defined(TARGET_BYZANCE_YODAG2)
#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000) /* Base @ of Sector 0, 16 Kbyte */
#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000) /* Base @ of Sector 1, 16 Kbyte */
#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000) /* Base @ of Sector 2, 16 Kbyte */
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000) /* Base @ of Sector 3, 16 Kbyte */
#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000) /* Base @ of Sector 4, 64 Kbyte */
#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000) /* Base @ of Sector 5, 128 Kbyte */
#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000) /* Base @ of Sector 6, 128 Kbyte */
#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000) /* Base @ of Sector 7, 128 Kbyte */
#endif

#if defined(TARGET_BYZANCE_WRLSKIT)  || defined(TARGET_BYZANCE_BUSKIT)
#define ADDR_FLASH_PAGE_SIZE  2048
#endif

enum 
{
  FLASHIF_OK = 0,
  FLASHIF_ERASEKO,
  FLASHIF_WRITINGCTRL_ERROR,
  FLASHIF_WRITING_ERROR
};
  
enum{
  FLASHIF_PROTECTION_NONE         = 0x0,
  FLASHIF_PROTECTION_PCROPENABLED = 0x1,
  FLASHIF_PROTECTION_WRPENABLED   = 0x2,
  FLASHIF_PROTECTION_RDPENABLED   = 0x4,
};

#if defined(TARGET_BYZANCE_YODAG2)
#ifndef USER_FLASH_END_ADDRESS
#define USER_FLASH_END_ADDRESS        0x0807FFFF // 512 KiB
#endif
#endif

#if defined(TARGET_BYZANCE_WRLSKIT)  || defined(TARGET_BYZANCE_BUSKIT)
#ifndef USER_FLASH_END_ADDRESS
#define USER_FLASH_END_ADDRESS        0x0803FFFF // 256 KiB
#endif
#endif

/* Define the user application size */
#ifndef USER_FLASH_SIZE
#define USER_FLASH_SIZE   (USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS + 1)
#endif

/* Define the address from where user application will be loaded.
   Note: the 1st sector 0x08000000-0x08003FFF is reserved for the IAP code */
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   (uint32_t)0x08010000
#endif

/* Define bitmap representing user flash area that could be write protected (check restricted to pages 8-39). */
#define FLASH_SECTOR_TO_BE_PROTECTED (OB_WRP_SECTOR_0 | OB_WRP_SECTOR_1 | OB_WRP_SECTOR_2 | OB_WRP_SECTOR_3 |\
                                      OB_WRP_SECTOR_4 | OB_WRP_SECTOR_5 | OB_WRP_SECTOR_6 | OB_WRP_SECTOR_7 )

/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
void              FLASH_If_Init(void);
uint32_t          FLASH_If_Erase(uint32_t StartAddress, uint32_t EndAddress);
uint32_t          FLASH_If_Write(uint32_t FlashAddress, uint32_t* Data, uint32_t DataLength);
uint16_t          FLASH_If_GetWriteProtectionStatus(void);
HAL_StatusTypeDef FLASH_If_WriteProtectionConfig(uint32_t modifier);

#endif

#endif  /* __FLASH_IF_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
