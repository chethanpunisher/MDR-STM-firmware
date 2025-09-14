#include "main.h"
#include "config.h"
#include "stdio.h"
#include <stdbool.h>
/*
 * We'll put our two int16_t values at the very beginning of Sector 7:
 *   Flash_base_address_for_user_data = 0x0806_0000
 *   We write:
 *     int16_t  data0  @ 0x0806_0000  (half-word)
 *     int16_t  data1  @ 0x0806_0002  (half-word)
 *
 * You could also add a CRC or "valid flag" if you want extra safety.
 */
#define USER_DATA_SECTOR         FLASH_SECTOR_7
#define USER_DATA_START_ADDRESS  ((uint32_t)0x08060000U)
#define USER_DATA_VALID_FLAG     ((uint16_t)0xA5A5U)  // optional: to mark "initialized"

/* Flash memory layout for temperature data */
#define TEMP_DATA_SECTOR         FLASH_SECTOR_7
#define TEMP_DATA_START_ADDRESS  ((uint32_t)0x08060000U)
#define TEMP_DATA_VALID_FLAG     ((uint16_t)0xA5A5U)

/* Structure to hold all temperature-related values */
typedef struct {
    float tempSetPoint;
    float temp1Calib;
    float temp2Calib;
} Temp_Data_t;

/* Temperature data flash service functions */
HAL_StatusTypeDef Temp_Data_Save(Temp_Data_t *tempData);
bool Temp_Data_Load(Temp_Data_t *tempData);
void Temp_Data_Erase(void);

/* Legacy functions - kept for backward compatibility */
void flash_svc_write(uint16_t *data, uint32_t size);
void flash_svc_read(uint16_t *data, uint32_t size);
void flash_svc_erase(uint32_t size);


