#include "comm_exec.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>  // For uint16_t

/* Private variables */
osThreadId_t CommTaskHandle;
const osThreadAttr_t CommTask_attributes = {
  .name = "CommTask",
  .stack_size = 1280 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

uint8_t mode = 0;
uint32_t offTime = 0;
uint8_t triggerFlg = 0;
float tempSetPoint = 0.0f;  // Temperature setpoint
float temp1Calib = 0.0f;    // Temperature sensor 1 calibration
float temp2Calib = 0.0f;    // Temperature sensor 2 calibration
float temp1Fac = 1.0f;      // Temperature sensor 1 factor
float temp2Fac = 1.0f;      // Temperature sensor 2 factor

#define MAX_CMD_LENGTH 128
static char cmdBuffer[MAX_CMD_LENGTH];
static uint16_t cmdBufferIndex = 0;

/* Private function prototypes */
static void CommTask_Function(void *argument);
static void ParseCommand(char *cmd);

/**
  * @brief Initialize the communication task
  * @param None
  * @retval None
  */
void CommTask_Init(void)
{
  /* Create the thread(s) */
  CommTaskHandle = osThreadNew(CommTask_Function, NULL, &CommTask_attributes);
}

/**
  * @brief Start the communication task
  * @param None
  * @retval None
  */
void CommTask_Start(void)
{
  /* Prime the first receive */
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, UserRxBufferFS);
  USBD_CDC_ReceivePacket(&hUsbDeviceFS);
}

/**
  * @brief Print formatted string over USB
  * @param format: Format string
  * @param ...: Variable arguments
  * @retval None
  */
void UART_Printf(const char *format, ...)
{
  char buffer[128];
  va_list args;
  va_start(args, format);
  int len = vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  if (len > 0) {
    CDC_Transmit_FS((uint8_t*)buffer, len);
  }
}

/**
  * @brief Parse incoming command
  * @param cmd: Command string to parse
  * @retval None
  */
static void ParseCommand(char *cmd)
{
    char *token;
    char *saveptr;
    uint32_t value;
    float floatValue;
    char param[32] = {0};  // Buffer to store the parameter
    
    /* Get first token (should be "set" or "stop") */
    token = strtok_r(cmd, " ", &saveptr);
    if (token == NULL) {
        UART_Printf("Invalid command format\r\n");
        return;
    }
    
    /* Handle "stop" command */
    if (strcmp(token, "stop") == 0) {
        // Leave blank for now as requested
        UART_Printf("Stop command received\r\n");
        // mode = 0;
        // triggerFlg = 0;
        if(mode == 3)
        { 
            mode = 0;
        }
        offTime = 0;
        return;
    }
    
    /* Handle "set" commands */
    if (strcmp(token, "set") != 0) {
        UART_Printf("Invalid command format. Use 'set <parameter> <value>' or 'stop'\r\n");
        return;
    }
    
    /* Get second token (parameter name) */
    token = strtok_r(NULL, " ", &saveptr);
    if (token == NULL) {
        UART_Printf("Missing parameter\r\n");
        return;
    }
    
    /* Store the parameter */
    strncpy(param, token, sizeof(param) - 1);
    
    /* Handle "tare" command which doesn't need a value */
    if (strcmp(param, "tare") == 0) {
        LoadCell_Tare();
        return;
    }
    
    /* Get third token (the number) */
    token = strtok_r(NULL, " ", &saveptr);
    if (token == NULL) {
        UART_Printf("Missing value\r\n");
        return;
    }
    
    /* Check if there are any remaining tokens */
    if (strtok_r(NULL, " ", &saveptr) != NULL) {
        UART_Printf("Extra parameters found in command: %s\r\n", cmd);
        return;
    }
    
    /* Process the command */
    if (strcmp(param, "mode") == 0) {
        value = atoi(token);
        if (value == 1) {
            triggerFlg = 1;
        }
        else {
            triggerFlg = 0;
            mode = (uint8_t)value;
        }
        UART_Printf("Mode set to: %d\r\n", mode);
    }
    else if (strcmp(param, "runTime") == 0) {
        value = atoi(token);
        offTime = value;
        UART_Printf("Run time set to: %d\r\n", offTime);
    }
    else if (strcmp(param, "tempSetPoint") == 0) {
        floatValue = atof(token);
        tempSetPoint = floatValue;
        RTD_Temp_SetTempSetPoint(tempSetPoint);
        UART_Printf("Temperature setpoint set to: %.2f\r\n", tempSetPoint);
    }
    else if (strcmp(param, "temp1calib") == 0) {
        floatValue = atof(token);
        temp1Calib = floatValue;
        RTD_Temp_Calibrate(1, temp1Calib);
        UART_Printf("Temperature sensor 1 calibration set to: %.2f\r\n", temp1Calib);
    }
    else if (strcmp(param, "temp2calib") == 0) {
        floatValue = atof(token);
        temp2Calib = floatValue;
        RTD_Temp_Calibrate(2, temp2Calib);
        UART_Printf("Temperature sensor 2 calibration set to: %.2f\r\n", temp2Calib);
    }
    else if (strcmp(param, "temp1Fac") == 0) {
        floatValue = atof(token);
        temp1Fac = floatValue;
        RTD_Temp_SetFactor(1, temp1Fac);
        UART_Printf("Temperature sensor 1 factor set to: %.2f\r\n", temp1Fac);
    }
    else if (strcmp(param, "temp2Fac") == 0) {
        floatValue = atof(token);
        temp2Fac = floatValue;
        RTD_Temp_SetFactor(2, temp2Fac);
        UART_Printf("Temperature sensor 2 factor set to: %.2f\r\n", temp2Fac);
    }
    else {
        UART_Printf("Unknown parameter. Use 'mode', 'runTime', 'tempSetPoint', 'temp1calib', 'temp2calib', 'temp1Fac', 'temp2Fac', or 'tare'\r\n");
    }
}

/**
  * @brief Communication task function
  * @param argument: Not used
  * @retval None
  */
static void CommTask_Function(void *argument)
{
  /* init code for USB_DEVICE */
  MX_USB_DEVICE_Init();

  /* Start USB reception */
  CommTask_Start();

  /* Infinite loop */
  for(;;)
  {
    if (appRxLen)
    {
      /* Process incoming data */
      for(uint16_t i = 0; i < appRxLen; i++)
      {
        /* Check for buffer overflow */
        if(cmdBufferIndex >= MAX_CMD_LENGTH - 1)
        {
          cmdBufferIndex = 0;  // Reset buffer on overflow
          UART_Printf("Command buffer overflow\r\n");
          break;
        }

        /* Add character to buffer */
        cmdBuffer[cmdBufferIndex] = appRxBuf[i];
        
        /* Check for newline */
        if(appRxBuf[i] == '\n')
        {
          cmdBuffer[cmdBufferIndex] = '\0';  // Null terminate the command
          
          /* Parse the command */
          ParseCommand(cmdBuffer);
          
          /* Reset buffer */
          cmdBufferIndex = 0;
        }
        else
        {
          cmdBufferIndex++;
        }
      }
      
      /* Clear the receive length */
      appRxLen = 0;
    }
    osDelay(100);
  }
}
