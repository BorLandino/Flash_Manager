#ifndef __FlashManager_H
#define __FlashManager_H

#include "stdint.h"
#include "string.h" 

// для GD32f303vct6
#ifndef FLASH_PAGE
  #define FLASH_PAGE                      (0x0800)        // Размер страницы
#endif
#ifndef FLASH_START_ADDRESS
  #define FLASH_START_ADDRESS             (0x08000000)    // Смещение flash
#endif
#ifndef FLASH_SIZE
  #define FLASH_SIZE                      (0x00040000)     // Размер flash
#endif
#ifndef FLASH_END_ADDRESS
  #define FLASH_END_ADDRESS               (0x08000000 + FLASH_SIZE - 1)
#endif

// Для отключения проверки валидности переменных
// #define USE_FULL_ASSERT_DISABLE

// Для включения проверки изменений данных при обновлении
// #define CHECK_UPDATE

typedef enum {
    FM_OK = 0,
    FM_ERR_NULL = -1,
    FM_ERR_BLOCKED = -2,
    FM_ERR_INVALID_SIZE = -3,
    FM_ERR_OUT_OF_BOUNDS = -4,
    FM_ERR_LOAD_FAILED = -5,
    FM_ERR_SAVE_FAILED = -6,
    FM_ERR_FUNCTIONS_NOT_SET = -7
} FM_Result;

// 16 + FLASH_PAGE
typedef struct
{
  uint32_t start_address;
  uint32_t length;

  uint32_t buffer_start_address;
  uint8_t block;
  uint8_t exists_update;
  uint8_t buffer_loaded;
  uint8_t buffer[FLASH_PAGE];
} FlashManager_t;

FM_Result FlashManager_SetFunction(
                      int8_t (*_FlashErase)(uint32_t address, uint32_t length),
                      int8_t (*_FlashWrite)(uint32_t address, const void* data, uint32_t length),
                      int8_t (*_FlashRead) (uint32_t address, void* data, uint32_t length));

FM_Result FlashManager_Init(FlashManager_t* fm, uint32_t start_address, uint32_t length);
FM_Result FlashManager_Update(FlashManager_t* fm, uint32_t address, const void* const data, uint32_t sizeofdata);
FM_Result FlashManager_Save(FlashManager_t* fm);
#endif
