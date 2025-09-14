#include "main.h"
#include "cmsis_os.h"
#include "usb_device.h"
#include "balaji_infotech_machine_controller_v1.h"
#include "comm_exec.h"
#include "load_cell_svc.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "string.h"
#include "math.h"
#include <stdarg.h>
#include <stdint.h>
#include "max31865.h"
#include "RTD_temp_svc.h"
#include "config.h"
#include "Relay_SSR_svc.h"
/* USER CODE END Includes */



/* Private variables ---------------------------------------------------------*/

/* Task handle and attributes */
osThreadId_t Serial_transRecHandle;
const osThreadAttr_t Serial_transRec_attributes = {
    .name = "Serial_transRec",
    .stack_size = 128 * 4,
    .priority = (osPriority_t) osPriorityNormal,
};

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void StartDefaultTask(void *argument);

/* USER CODE BEGIN PFP */
// void UART_Printf1(const char *format, ...)
// {
//   char buffer[128];
//   va_list args;
//   va_start(args, format);
//   int len = vsnprintf(buffer, sizeof(buffer), format, args);
//   va_end(args);
//   if (len > 0) {
//     CDC_Transmit_FS((uint8_t*)buffer, len);
//   }
// }

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
void StartDefaultTask(void *argument)
{
  /* Infinite loop */
  for(;;)
  {
    /* Add your task code here */
    osDelay(10000);
  }
}

/**
  * @brief  The application entry point.
  * @retval int
  */
void main(void)
{
    /* Initialize HAL */
    HAL_Init();

    /* Initialize board using BSP */
    BALAJI_Board_v1_Init();

    /* Initialize USB device */
    MX_USB_DEVICE_Init();

    /* Initialize RTOS */
    osKernelInitialize();

    /* Create the thread(s) */
    Serial_transRecHandle = osThreadNew(StartDefaultTask, NULL, &Serial_transRec_attributes);

    /* Initialize communication task */
    CommTask_Init();

    /* Initialize load cell */
    LoadCell_Init();

    /* Initialize RTD temperature service */
    RTD_Temp_Init();

    /* Initialize relay and SSR */
    Relay_SSR_Init();

    /* Start scheduler */
    osKernelStart();

    /* Infinite loop */
    // while (1)
    // {
    //     // HAL_Delay(1000);
    // }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
    /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */
    __disable_irq();
    while (1)
    {
    }
    /* USER CODE END Error_Handler_Debug */
}