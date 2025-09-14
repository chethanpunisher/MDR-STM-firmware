#include "flash_svc.h"


/**
  * @brief  Erases the entire sector TEMP_DATA_SECTOR (sector 7).
  * @retval HAL status
  */
static HAL_StatusTypeDef Erase_Temp_Data_Sector(void)
{
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError = 0;

    // Unlock Flash
    HAL_FLASH_Unlock();

    // Fill the erase structure
    EraseInitStruct.TypeErase    = FLASH_TYPEERASE_SECTORS;
    EraseInitStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    EraseInitStruct.Sector       = TEMP_DATA_SECTOR;
    EraseInitStruct.NbSectors    = 1;

    // Actually erase the sector
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError);

    // Lock Flash again
    HAL_FLASH_Lock();
    return status;
}


/**
  * @brief  Save temperature data into Flash
  * @param  tempData: Pointer to temperature data structure
  * @retval HAL_OK on success, or HAL_ERROR/HAL_BUSY/etc. on failure
  */
HAL_StatusTypeDef Temp_Data_Save(Temp_Data_t *tempData)
{
    HAL_StatusTypeDef status;

    // 1) Unlock Flash and erase the sector
    status = Erase_Temp_Data_Sector();
    if (status != HAL_OK)
    {
        return status;
    }

    // 2) Unlock again and program data
    HAL_FLASH_Unlock();

    // Write valid flag
    status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,
                             TEMP_DATA_START_ADDRESS,
                             (uint64_t)TEMP_DATA_VALID_FLAG);
    if (status != HAL_OK)
    {
        HAL_FLASH_Lock();
        return status;
    }

    // Write temperature data
    uint32_t addr = TEMP_DATA_START_ADDRESS + 2;
    uint32_t *data = (uint32_t *)tempData;
    for (int i = 0; i < sizeof(Temp_Data_t) / 4; i++)
    {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                                 addr,
                                 (uint64_t)data[i]);
        if (status != HAL_OK)
        {
            HAL_FLASH_Lock();
            return status;
        }
        addr += 4;
    }

    HAL_FLASH_Lock();
    return HAL_OK;
}


/**
  * @brief  Load temperature data from Flash
  * @param  tempData: Pointer to temperature data structure
  * @retval true if data is valid, false if Flash hasn't been initialized
  */
bool Temp_Data_Load(Temp_Data_t *tempData)
{
    uint16_t flag = *(uint16_t *)(TEMP_DATA_START_ADDRESS);

    if (flag != TEMP_DATA_VALID_FLAG)
    {
        return false;
    }

    // Read back the stored data
    uint32_t *data = (uint32_t *)tempData;
    uint32_t addr = TEMP_DATA_START_ADDRESS + 2;
    for (int i = 0; i < sizeof(Temp_Data_t) / 4; i++)
    {
        data[i] = *(uint32_t *)addr;
        addr += 4;
    }
    return true;
}


/**
  * @brief  Erase temperature data from Flash
  * @retval None
  */
void Temp_Data_Erase(void)
{
    Erase_Temp_Data_Sector();
}


/* Legacy functions - kept for backward compatibility */
void flash_svc_write(uint16_t *data, uint32_t size)
{
    Temp_Data_t tempData;
    tempData.tempSetPoint = *(float *)&data[0];
    tempData.temp1Calib = 0.0f;
    tempData.temp2Calib = 0.0f;
    
    HAL_StatusTypeDef status = Temp_Data_Save(&tempData);
    UART_Printf("flash_svc_write: %d\n", status);
}

void flash_svc_read(uint16_t *data, uint32_t size)
{
    Temp_Data_t tempData;
    if (Temp_Data_Load(&tempData))
    {
        *(float *)&data[0] = tempData.tempSetPoint;
        *(float *)&data[2] = tempData.temp1Calib;
        *(float *)&data[4] = tempData.temp2Calib;
    }
    UART_Printf("flash_svc_read: %f\n", tempData.tempSetPoint);
    UART_Printf("flash_svc_read: %f\n", tempData.temp1Calib);
    UART_Printf("flash_svc_read: %f\n", tempData.temp2Calib);
}

void flash_svc_erase(uint32_t size)
{
    Temp_Data_Erase();
}


