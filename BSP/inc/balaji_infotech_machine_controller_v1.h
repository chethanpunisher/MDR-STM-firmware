#ifndef BALAJI_INFOTECH_MACHINE_CONTROLLER_V1_H
#define BALAJI_INFOTECH_MACHINE_CONTROLLER_V1_H

#include "main.h"

/* Exported types */
extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi2;
extern DMA_HandleTypeDef hdma_spi1_rx;
extern DMA_HandleTypeDef hdma_spi1_tx;
extern DMA_HandleTypeDef hdma_spi2_rx;
extern DMA_HandleTypeDef hdma_spi2_tx;
extern TIM_HandleTypeDef htim2;

/* Exported functions */
void BALAJI_Board_v1_Init(void);

#endif /* BALAJI_INFOTECH_MACHINE_CONTROLLER_V1_H */
