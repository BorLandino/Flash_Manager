#include "FlashManager.h"

#ifndef MIN
  #define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif

int8_t (*FlashErase)(uint32_t address, uint32_t length);
int8_t (*FlashWrite)(uint32_t address, const void* data,  uint32_t length);
int8_t (*FlashRead)(uint32_t address, void* data, uint32_t length);

FM_Result FlashManager_SetFunction(int8_t (*_FlashErase)(uint32_t address, uint32_t length), 
                              int8_t (*_FlashWrite)(uint32_t address, const void* data,  uint32_t length), 
                              int8_t (*_FlashRead)(uint32_t address, void* data, uint32_t length))
{
  if(_FlashErase == NULL || _FlashWrite == NULL || _FlashRead == NULL)
    {return FM_ERR_NULL;}
  FlashErase = _FlashErase;
  FlashWrite = _FlashWrite;
  FlashRead = _FlashRead;
  return FM_OK;
}

FM_Result FlashManager_Init(FlashManager_t* fm, uint32_t start_address, uint32_t length)
{
  #ifndef USE_FULL_ASSERT_DISABLE
  if(fm == NULL) 
    {return FM_ERR_NULL;}
  #endif
  // Проверка границ
  if(start_address < FLASH_START_ADDRESS)
    {return FM_ERR_OUT_OF_BOUNDS;}
  if(start_address + length > FLASH_START_ADDRESS + FLASH_SIZE)
    {return FM_ERR_OUT_OF_BOUNDS;}
  
  fm->start_address = start_address;
  fm->length = length;
  
  fm->buffer_start_address = 0;
  //fm->save_available = 0;
  fm->buffer_loaded = 0;
  
  fm->exists_update = 0;
  fm->block = 0;
  return FM_OK;
}

// Загрузка данных из флеш в буфер
FM_Result BufferLoad(FlashManager_t* fm, uint32_t address)
{
  uint32_t page_number;
  uint32_t page_start; 
  
  #ifndef USE_FULL_ASSERT_DISABLE
  if(fm == NULL || FlashRead == NULL)
    {return FM_ERR_NULL;}
  #endif
  
  if(fm->buffer_loaded && fm->buffer_start_address == (address / FLASH_PAGE) * FLASH_PAGE)
    return FM_OK;  // уже загружено
  
  // Проверка границ
  if(address < fm->start_address) 
    {return FM_ERR_OUT_OF_BOUNDS;}
  
  // Вычисляем начало страницы по адресу обращения
  page_number = address / FLASH_PAGE;  
  page_start = page_number * FLASH_PAGE;
  
  if(page_start + FLASH_PAGE > fm->start_address + fm->length) 
    {return FM_ERR_OUT_OF_BOUNDS;}
  
  fm->buffer_start_address = page_number * FLASH_PAGE;
  
  
  if(FlashRead(fm->buffer_start_address, fm->buffer, FLASH_PAGE) != FM_OK)
    {return FM_ERR_LOAD_FAILED;}
  fm->buffer_loaded = 1;
  return FM_OK;
}

// Сохранение данных из буфера во флеш
FM_Result BufferSave(FlashManager_t* fm)
{
  #ifndef USE_FULL_ASSERT_DISABLE
  if(fm == NULL || FlashErase == NULL || FlashWrite == NULL) 
    {return FM_ERR_NULL;}
  #endif
  
  if(fm->exists_update == 0)
    {return FM_OK;}
  if(FlashErase(fm->buffer_start_address, FLASH_PAGE) != FM_OK)
    {return FM_ERR_SAVE_FAILED;}
  if(FlashWrite(fm->buffer_start_address, fm->buffer, FLASH_PAGE) != FM_OK)
    {return FM_ERR_SAVE_FAILED;}
  fm->exists_update = 0;
  return FM_OK;
}

FM_Result FlashManager_Save(FlashManager_t* fm)
{
  return BufferSave(fm);
}
// Функция обновления данных
FM_Result FlashManager_Update(FlashManager_t* fm, uint32_t address, const void* const data, uint32_t sizeofdata)
{
  uint32_t i;
  uint32_t offset = 0;
  uint32_t sizeofpart = 0;
  
  #ifndef USE_FULL_ASSERT_DISABLE
  if(fm == NULL) 
    {return FM_ERR_NULL;}
  #endif
  // Проверяем, разрешено ли обновлять кеш
  if(fm->block)
    {return FM_ERR_BLOCKED;}
  // Проверяем размер
  if(sizeofdata == 0)
    {return FM_ERR_INVALID_SIZE;}
  // Проверяем граница записи
  if(address + sizeofdata > fm->start_address + fm->length)
    {return FM_ERR_OUT_OF_BOUNDS;}
  if(address < fm->start_address)
    {return FM_ERR_OUT_OF_BOUNDS;}
    
  if(!fm->buffer_loaded)
  {
    if(BufferLoad(fm, address) != FM_OK)
      {return FM_ERR_LOAD_FAILED;}
  }
  
  // Запрещаем еще один вызов обновления данных
  fm->block = 1;
  // Если буфер еще не загружен, то загружаем его
  do
  {
    // Если область буфера не совпадает с назначением данных,
    // сохраняем текущий буфер во флеш
    // и загружаем новую область для изменения
    if(fm->buffer_start_address > address || fm->buffer_start_address + FLASH_PAGE - 1 < address)
    {
      if(BufferSave(fm) != FM_OK)
        {fm->block = 0; return FM_ERR_SAVE_FAILED;}
      fm->buffer_start_address += FLASH_PAGE;
      if(BufferLoad(fm, address) != FM_OK)
        {fm->block = 0; return FM_ERR_LOAD_FAILED;}
    }
    // Вычисляем смещение от начала буфера
    offset = address - fm->buffer_start_address;
    // Вычисляем количество записываемых данных
    sizeofpart = MIN(sizeofdata, FLASH_PAGE - offset);
    // Копируем данные, учитывая смещение и размер
    #ifdef CHECK_UPDATE
      for(i = 0; i < sizeofpart; i++)
      {
        // Если хоть один байт изменен, то копируем всю страницу
        if((fm->buffer[offset + i]) != ((uint8_t*)data)[i])
        {
          memcpy(&fm->buffer[offset], data, sizeofpart);
          fm->exists_update = 1;
          break;
        }
      }
    #else
      memcpy(&fm->buffer[offset], data, sizeofpart); 
      fm->exists_update = 1;
    #endif
    //fm->save_available = 1;
    // Смещаем буфер 
    address += sizeofpart;
    // Уменьшаем размер копируемых данных
    sizeofdata -= sizeofpart;
  }
  while(sizeofdata != 0);
  // Разрешаем обновление данных
  fm->block = 0;
  return FM_OK;
}
