#include "Relay_SSR_svc.h"
#include "balaji_infotech_machine_controller_v1.h"
#include "config.h"


/* Private variables */
static Relay_SSR_Handle_t relay_ssr;
static osThreadId_t relaySSRTaskHandle;
static const osThreadAttr_t relaySSRTask_attributes = {
    .name = "RelaySSRTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes */
static void RelaySSRTask_Function(void *argument);

/**
  * @brief  Initialize the Relays and SSRs
  * @retval None
  */
void Relay_SSR_Init(void)
{
    /* Initialize GPIO pins for Relays */
    relay_ssr.relay1_gpio = RELAY_1_GPIO_Port;
    relay_ssr.relay1_pin = RELAY_1_Pin;
    relay_ssr.relay2_gpio = RELAY_2_GPIO_Port;
    relay_ssr.relay2_pin = RELAY_2_Pin;
    relay_ssr.relay3_gpio = RELAY_3_GPIO_Port;
    relay_ssr.relay3_pin = RELAY_3_Pin;
    relay_ssr.relay4_gpio = RELAY_4_GPIO_Port;
    relay_ssr.relay4_pin = RELAY_4_Pin;
    
    /* Initialize GPIO pins for SSRs */
    relay_ssr.ssr1_gpio = SSR_1_GPIO_Port;
    relay_ssr.ssr1_pin = SSR_1_Pin;
    relay_ssr.ssr2_gpio = SSR_2_GPIO_Port;
    relay_ssr.ssr2_pin = SSR_2_Pin;
    
    /* Initialize states to OFF */
    relay_ssr.relay1_state = 0;
    relay_ssr.relay2_state = 0;
    relay_ssr.relay3_state = 0;
    relay_ssr.relay4_state = 0;
    relay_ssr.ssr1_state = 0;
    relay_ssr.ssr2_state = 0;
    
    /* Set initial states */
    HAL_GPIO_WritePin(relay_ssr.relay1_gpio, relay_ssr.relay1_pin, OFF);
    HAL_GPIO_WritePin(relay_ssr.relay2_gpio, relay_ssr.relay2_pin, OFF);
    HAL_GPIO_WritePin(relay_ssr.relay3_gpio, relay_ssr.relay3_pin, OFF);
    HAL_GPIO_WritePin(relay_ssr.relay4_gpio, relay_ssr.relay4_pin, OFF);
    HAL_GPIO_WritePin(relay_ssr.ssr1_gpio, relay_ssr.ssr1_pin, OFF);
    HAL_GPIO_WritePin(relay_ssr.ssr2_gpio, relay_ssr.ssr2_pin, OFF);
    
    /* Create Relay SSR task */
    relaySSRTaskHandle = osThreadNew(RelaySSRTask_Function, NULL, &relaySSRTask_attributes);
    if (relaySSRTaskHandle == NULL) {
        UART_Printf("Relay SSR Task Creation Failed\r\n");
        Error_Handler();
    }
}

/**
  * @brief  Set Relay state
  * @param  relay_num: Relay number (1-4)
  * @param  state: 1 for ON, 0 for OFF
  * @retval None
  */
void Relay_SSR_SetRelay(uint8_t relay_num, uint8_t state)
{
    switch(relay_num) {
        case 1:
            relay_ssr.relay1_state = state;
            HAL_GPIO_WritePin(relay_ssr.relay1_gpio, relay_ssr.relay1_pin, state ? ON : OFF);
            break;
        case 2:
            relay_ssr.relay2_state = state;
            HAL_GPIO_WritePin(relay_ssr.relay2_gpio, relay_ssr.relay2_pin, state ? ON : OFF);
            break;
        case 3:
            relay_ssr.relay3_state = state;
            HAL_GPIO_WritePin(relay_ssr.relay3_gpio, relay_ssr.relay3_pin, state ? ON : OFF);
            break;
        case 4:
            relay_ssr.relay4_state = state;
            HAL_GPIO_WritePin(relay_ssr.relay4_gpio, relay_ssr.relay4_pin, state ? ON : OFF);
            break;
    }
}

/**
  * @brief  Set SSR state
  * @param  ssr_num: SSR number (1-2)
  * @param  state: 1 for ON, 0 for OFF
  * @retval None
  */
void Relay_SSR_SetSSR(uint8_t ssr_num, uint8_t state)
{
    switch(ssr_num) {
        case 1:
            relay_ssr.ssr1_state = state;
            HAL_GPIO_WritePin(relay_ssr.ssr1_gpio, relay_ssr.ssr1_pin, state ? ON : OFF);
            break;
        case 2:
            relay_ssr.ssr2_state = state;
            HAL_GPIO_WritePin(relay_ssr.ssr2_gpio, relay_ssr.ssr2_pin, state ? ON : OFF);
            break;
    }
}

/**
  * @brief  Get current Relay state
  * @param  relay_num: Relay number (1-4)
  * @retval uint8_t Current Relay state
  */
uint8_t Relay_SSR_GetRelayState(uint8_t relay_num)
{
    switch(relay_num) {
        case 1: return relay_ssr.relay1_state;
        case 2: return relay_ssr.relay2_state;
        case 3: return relay_ssr.relay3_state;
        case 4: return relay_ssr.relay4_state;
        default: return 0;
    }
}

/**
  * @brief  Get current SSR state
  * @param  ssr_num: SSR number (1-2)
  * @retval uint8_t Current SSR state
  */
uint8_t Relay_SSR_GetSSRState(uint8_t ssr_num)
{
    switch(ssr_num) {
        case 1: return relay_ssr.ssr1_state;
        case 2: return relay_ssr.ssr2_state;
        default: return 0;
    }
}

/**
  * @brief  Relay SSR task function
  * @param  argument: Not used
  * @retval None
  */
static void RelaySSRTask_Function(void *argument)
{
    /* Initial delay to ensure system is stable */
    osDelay(100);
    
    for(;;)
    {
        /* Task runs every 1000ms */
        // UART_Printf("Relay States: %d %d %d %d, SSR States: %d %d\r\n", 
        //            relay_ssr.relay1_state,
        //            relay_ssr.relay2_state,
        //            relay_ssr.relay3_state,
        //            relay_ssr.relay4_state,
        //            relay_ssr.ssr1_state,
        //            relay_ssr.ssr2_state);

        if ((triggerFlg == 1) && (offTime > 0)) {
            HAL_GPIO_WritePin(RELAY_1_GPIO_Port, RELAY_1_Pin, ON);
            osDelay(1000);
            HAL_GPIO_WritePin(RELAY_2_GPIO_Port, RELAY_2_Pin, ON);
            osDelay(1000);
            HAL_GPIO_WritePin(RELAY_3_GPIO_Port, RELAY_3_Pin, ON);
            osDelay(1000);
            HAL_GPIO_WritePin(RELAY_4_GPIO_Port, RELAY_4_Pin, ON);
            osDelay(3000);
            mode = 1;
            triggerFlg = 0;
            // osDelay(1000);
        }

        osDelay(500);
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        /* This code runs every 1 second */
        /* e.g.: toggle an LED, increment a counter, send a message... */
        if((offTime == 0) && (mode == 1) )
        {
            mode = 0;
            HAL_GPIO_WritePin(RELAY_1_GPIO_Port, RELAY_1_Pin, OFF);
            HAL_GPIO_WritePin(RELAY_2_GPIO_Port, RELAY_2_Pin, OFF);
            HAL_GPIO_WritePin(RELAY_3_GPIO_Port, RELAY_3_Pin, OFF);
            HAL_GPIO_WritePin(RELAY_4_GPIO_Port, RELAY_4_Pin, OFF);
            UART_Printf("Ack 1\r\n");
        }
        if((offTime > 0) && (mode == 1))
        {
            offTime--;
        }
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    }
}