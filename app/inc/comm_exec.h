#ifndef COMM_EXEC_H
#define COMM_EXEC_H

#include "main.h"
#include "cmsis_os.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
#include "config.h"
#include "load_cell_svc.h"
#include "Relay_SSR_svc.h"
#include "RTD_temp_svc.h"
#include "flash_svc.h"

/* Exported types */
extern osThreadId_t CommTaskHandle;
extern const osThreadAttr_t CommTask_attributes;

/* Exported variables */
extern uint8_t UserRxBufferFS[APP_RX_DATA_SIZE];
extern uint8_t UserTxBufferFS[APP_TX_DATA_SIZE];
extern uint8_t appRxBuf[APP_RX_BUF_SIZE];
extern volatile uint32_t appRxLen;


/* Exported functions */
void CommTask_Init(void);
void CommTask_Start(void);

#endif /* COMM_EXEC_H */