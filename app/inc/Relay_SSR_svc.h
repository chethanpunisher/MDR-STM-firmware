#ifndef RELAY_SSR_SVC_H
#define RELAY_SSR_SVC_H

#include "cmsis_os.h"
#include "config.h"
#include "main.h"

#define ON GPIO_PIN_RESET
#define OFF GPIO_PIN_SET

#define SSR_ON GPIO_PIN_SET
#define SSR_OFF GPIO_PIN_RESET

/* Exported types */
typedef struct {
    /* Relay GPIO configurations */
    GPIO_TypeDef* relay1_gpio;
    uint16_t relay1_pin;
    GPIO_TypeDef* relay2_gpio;
    uint16_t relay2_pin;
    GPIO_TypeDef* relay3_gpio;
    uint16_t relay3_pin;
    GPIO_TypeDef* relay4_gpio;
    uint16_t relay4_pin;
    
    /* SSR GPIO configurations */
    GPIO_TypeDef* ssr1_gpio;
    uint16_t ssr1_pin;
    GPIO_TypeDef* ssr2_gpio;
    uint16_t ssr2_pin;
    
    /* States */
    uint8_t relay1_state;
    uint8_t relay2_state;
    uint8_t relay3_state;
    uint8_t relay4_state;
    uint8_t ssr1_state;
    uint8_t ssr2_state;
} Relay_SSR_Handle_t;

/* Exported functions */
void Relay_SSR_Init(void);
void Relay_SSR_SetRelay(uint8_t relay_num, uint8_t state);
void Relay_SSR_SetSSR(uint8_t ssr_num, uint8_t state);
uint8_t Relay_SSR_GetRelayState(uint8_t relay_num);
uint8_t Relay_SSR_GetSSRState(uint8_t ssr_num);

#endif /* RELAY_SSR_SVC_H */
