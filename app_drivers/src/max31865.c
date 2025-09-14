#include "max31865.h"
#include "stm32f4xx_hal.h"  // For GPIO_TypeDef

/* DMA Buffers - One set per device */
#define MAX_DEVICES 4
static uint8_t spiTxBuf[MAX_DEVICES][MAX31865_SPI_BUF_SIZE];
static uint8_t spiRxBuf[MAX_DEVICES][MAX31865_SPI_BUF_SIZE];
static volatile uint8_t dmaTransferComplete[MAX_DEVICES] = {0};

/* Private function to handle NSS pin */
static void NSS_Low(MAX31865_Handle_t *hmax) {
    HAL_GPIO_WritePin(hmax->nss_port, hmax->nss_pin, GPIO_PIN_RESET);
}

static void NSS_High(MAX31865_Handle_t *hmax) {
    HAL_GPIO_WritePin(hmax->nss_port, hmax->nss_pin, GPIO_PIN_SET);
}

/* Private function to get device index */
static uint8_t getDeviceIndex(MAX31865_Handle_t *hmax) {
    return ((uint32_t)hmax->hspi + (uint32_t)hmax->nss_port + hmax->nss_pin) % MAX_DEVICES;
}

/* Private function to read raw RTD value */
static MAX31865_Status_t readRTD(MAX31865_Handle_t *hmax, uint16_t *rtd) {
    MAX31865_ClearFault(hmax);
    MAX31865_EnableBias(hmax, 1);
    HAL_Delay(10);
    
    uint8_t config;
    MAX31865_GetConfig(hmax, &config);
    config |= MAX31865_CONFIG_1SHOT;
    MAX31865_SetConfig(hmax, config);
    HAL_Delay(65);  // Wait for conversion
    
    uint8_t msb, lsb;
    if (MAX31865_ReadRegister(hmax, MAX31865_RTD_MSB_REG, &msb) != MAX31865_OK) {
        return MAX31865_ERROR_SPI_RECEIVE;
    }
    
    if (MAX31865_ReadRegister(hmax, MAX31865_RTD_LSB_REG, &lsb) != MAX31865_OK) {
        return MAX31865_ERROR_SPI_RECEIVE;
    }
    
    *rtd = ((uint16_t)msb << 8) | lsb;
    *rtd >>= 1; // Remove fault bit
    
    MAX31865_EnableBias(hmax, 0); // Disable bias to reduce self-heating
    
    return MAX31865_OK;
}

/* Private function to calculate temperature from RTD value */
static float calculateTemperature(uint16_t RTDraw, float RTDnominal, float refResistor) {
    float Z1, Z2, Z3, Z4, Rt, temp;

    Rt = RTDraw;
    Rt /= 32768;
    Rt *= refResistor;

    Z1 = -MAX31865_RTD_A;
    Z2 = MAX31865_RTD_A * MAX31865_RTD_A - (4 * MAX31865_RTD_B);
    Z3 = (4 * MAX31865_RTD_B) / RTDnominal;
    Z4 = 2 * MAX31865_RTD_B;

    temp = Z2 + (Z3 * Rt);
    temp = (sqrt(temp) + Z1) / Z4;

    if (temp >= 0)
        return temp;

    // For negative temperatures, use polynomial approximation
    Rt /= RTDnominal;
    Rt *= 100; // normalize to 100 ohm

    float rpoly = Rt;

    temp = -242.02;
    temp += 2.2228 * rpoly;
    rpoly *= Rt; // square
    temp += 2.5859e-3 * rpoly;
    rpoly *= Rt; // ^3
    temp -= 4.8260e-6 * rpoly;
    rpoly *= Rt; // ^4
    temp -= 2.8183e-8 * rpoly;
    rpoly *= Rt; // ^5
    temp += 1.5243e-10 * rpoly;

    return temp;
}

/* DMA Callback Functions */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi) {
    for (int i = 0; i < MAX_DEVICES; i++) {
        if (dmaTransferComplete[i] == 0) {
            dmaTransferComplete[i] = 1;
            break;
        }
    }
}

void HAL_SPI_TxRxHalfCpltCallback(SPI_HandleTypeDef *hspi) {
    // Not used
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi) {
    // Not used
}

MAX31865_Status_t MAX31865_Init(MAX31865_Handle_t *hmax, SPI_HandleTypeDef *hspi, GPIO_TypeDef *nss_port, uint16_t nss_pin, MAX31865_RTDType_t rtd_type, MAX31865_Wire_t wires, MAX31865_Filter_t filter) {
    if (hmax == NULL || hspi == NULL) {
        return MAX31865_ERROR_INVALID_PARAM;
    }

    // Initialize handle
    hmax->hspi = hspi;
    hmax->nss_port = nss_port;
    hmax->nss_pin = nss_pin;
    hmax->rtd_type = rtd_type;
    hmax->wires = wires;
    hmax->filter = filter;

    // Initialize NSS pin
    NSS_High(hmax);
    
    // Set wire configuration
    MAX31865_SetWires(hmax, wires);
    
    // Disable bias voltage initially
    MAX31865_EnableBias(hmax, 0);
    
    // Disable auto conversion
    MAX31865_AutoConvert(hmax, 0);
    
    // Set fault thresholds to 0 and 0xFFFF
    MAX31865_WriteRegister(hmax, MAX31865_HIGH_FAULT_MSB_REG, 0xFF);
    MAX31865_WriteRegister(hmax, MAX31865_HIGH_FAULT_LSB_REG, 0xFF);
    MAX31865_WriteRegister(hmax, MAX31865_LOW_FAULT_MSB_REG, 0x00);
    MAX31865_WriteRegister(hmax, MAX31865_LOW_FAULT_LSB_REG, 0x00);
    
    // Clear any existing faults
    MAX31865_ClearFault(hmax);
    
    // Set filter frequency
    MAX31865_SetFilter(hmax, filter);
    
    return MAX31865_OK;
}

MAX31865_Status_t MAX31865_WriteRegister(MAX31865_Handle_t *hmax, uint8_t reg, uint8_t data) {
    if (hmax == NULL) {
        return MAX31865_ERROR_INVALID_PARAM;
    }

    uint8_t devIndex = getDeviceIndex(hmax);
    NSS_Low(hmax);
    
    // Prepare DMA buffers
    spiTxBuf[devIndex][0] = reg | 0x80;  // Write command
    spiTxBuf[devIndex][1] = data;        // Data to write
    
    // Fill remaining buffer with dummy bytes
    for (int i = 2; i < MAX31865_SPI_BUF_SIZE; i++) {
        spiTxBuf[devIndex][i] = 0xFF;
    }
    
    dmaTransferComplete[devIndex] = 0;
    
    // Start DMA transfer
    if (HAL_SPI_TransmitReceive_DMA(hmax->hspi, spiTxBuf[devIndex], spiRxBuf[devIndex], MAX31865_SPI_BUF_SIZE) != HAL_OK) {
        NSS_High(hmax);
        return MAX31865_ERROR_DMA;
    }
    
    // Wait for transfer to complete
    while (!dmaTransferComplete[devIndex]) {
        // Wait for DMA transfer to complete
    }
    
    NSS_High(hmax);
    return MAX31865_OK;
}

MAX31865_Status_t MAX31865_ReadRegister(MAX31865_Handle_t *hmax, uint8_t reg, uint8_t *data) {
    if (hmax == NULL || data == NULL) {
        return MAX31865_ERROR_INVALID_PARAM;
    }

    uint8_t devIndex = getDeviceIndex(hmax);
    NSS_Low(hmax);
    
    // Prepare DMA buffers
    spiTxBuf[devIndex][0] = reg & 0x7F;  // Read command
    
    // Fill remaining buffer with dummy bytes
    for (int i = 1; i < MAX31865_SPI_BUF_SIZE; i++) {
        spiTxBuf[devIndex][i] = 0xFF;
    }
    
    dmaTransferComplete[devIndex] = 0;
    
    // Start DMA transfer
    if (HAL_SPI_TransmitReceive_DMA(hmax->hspi, spiTxBuf[devIndex], spiRxBuf[devIndex], MAX31865_SPI_BUF_SIZE) != HAL_OK) {
        NSS_High(hmax);
        return MAX31865_ERROR_DMA;
    }
    
    // Wait for transfer to complete
    while (!dmaTransferComplete[devIndex]) {
        // Wait for DMA transfer to complete
    }
    
    *data = spiRxBuf[devIndex][1];  // First byte is command echo, second byte is data
    
    NSS_High(hmax);
    return MAX31865_OK;
}

MAX31865_Status_t MAX31865_SetConfig(MAX31865_Handle_t *hmax, uint8_t config) {
    return MAX31865_WriteRegister(hmax, MAX31865_CONFIG_REG, config);
}

MAX31865_Status_t MAX31865_GetConfig(MAX31865_Handle_t *hmax, uint8_t *config) {
    return MAX31865_ReadRegister(hmax, MAX31865_CONFIG_REG, config);
}

MAX31865_Status_t MAX31865_EnableBias(MAX31865_Handle_t *hmax, uint8_t enable) {
    uint8_t config;
    MAX31865_Status_t status = MAX31865_GetConfig(hmax, &config);
    if (status != MAX31865_OK) return status;
    
    if (enable) {
        config |= MAX31865_CONFIG_BIAS;
    } else {
        config &= ~MAX31865_CONFIG_BIAS;
    }
    
    return MAX31865_SetConfig(hmax, config);
}

MAX31865_Status_t MAX31865_AutoConvert(MAX31865_Handle_t *hmax, uint8_t enable) {
    uint8_t config;
    MAX31865_Status_t status = MAX31865_GetConfig(hmax, &config);
    if (status != MAX31865_OK) return status;
    
    if (enable) {
        config |= MAX31865_CONFIG_AUTO_CONV;
    } else {
        config &= ~MAX31865_CONFIG_AUTO_CONV;
    }
    
    return MAX31865_SetConfig(hmax, config);
}

MAX31865_Status_t MAX31865_SetWires(MAX31865_Handle_t *hmax, MAX31865_Wire_t wires) {
    uint8_t config;
    MAX31865_Status_t status = MAX31865_GetConfig(hmax, &config);
    if (status != MAX31865_OK) return status;
    
    if (wires == MAX31865_3WIRE) {
        config |= MAX31865_CONFIG_3WIRE;
    } else {
        config &= ~MAX31865_CONFIG_3WIRE;
    }
    
    return MAX31865_SetConfig(hmax, config);
}

MAX31865_Status_t MAX31865_SetFilter(MAX31865_Handle_t *hmax, MAX31865_Filter_t filter) {
    uint8_t config;
    MAX31865_Status_t status = MAX31865_GetConfig(hmax, &config);
    if (status != MAX31865_OK) return status;
    
    if (filter == MAX31865_50HZ) {
        config |= MAX31865_CONFIG_50HZ;
    } else {
        config &= ~MAX31865_CONFIG_50HZ;
    }
    
    return MAX31865_SetConfig(hmax, config);
}

MAX31865_Status_t MAX31865_OneShot(MAX31865_Handle_t *hmax) {
    uint8_t config;
    MAX31865_Status_t status = MAX31865_GetConfig(hmax, &config);
    if (status != MAX31865_OK) return status;
    
    config |= MAX31865_CONFIG_1SHOT;
    return MAX31865_SetConfig(hmax, config);
}

MAX31865_Status_t MAX31865_ReadTemperature(MAX31865_Handle_t *hmax, float *temperature) {
    if (hmax == NULL || temperature == NULL) {
        return MAX31865_ERROR_INVALID_PARAM;
    }

    uint16_t rtd;
    MAX31865_Status_t status = readRTD(hmax, &rtd);
    if (status != MAX31865_OK) {
        return status;
    }
    
    *temperature = calculateTemperature(rtd, hmax->rtd_type, MAX31865_REF_RESISTOR);
    return MAX31865_OK;
}

MAX31865_Status_t MAX31865_ReadFault(MAX31865_Handle_t *hmax, uint8_t *fault) {
    if (hmax == NULL || fault == NULL) {
        return MAX31865_ERROR_INVALID_PARAM;
    }
    return MAX31865_ReadRegister(hmax, MAX31865_FAULT_STATUS_REG, fault);
}

MAX31865_Status_t MAX31865_ClearFault(MAX31865_Handle_t *hmax) {
    if (hmax == NULL) {
        return MAX31865_ERROR_INVALID_PARAM;
    }

    uint8_t config;
    if (MAX31865_ReadRegister(hmax, MAX31865_CONFIG_REG, &config) != MAX31865_OK) {
        return MAX31865_ERROR_SPI_RECEIVE;
    }
    
    config |= MAX31865_CONFIG_FAULT_CLEAR;
    return MAX31865_WriteRegister(hmax, MAX31865_CONFIG_REG, config);
} 