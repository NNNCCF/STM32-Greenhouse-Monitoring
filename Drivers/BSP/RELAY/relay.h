#ifndef __RELAY_H
#define __RELAY_H

#include "stm32f1xx_hal.h"

#define RELAY1_GPIO_PORT GPIOG
#define RELAY1_GPIO_PIN  GPIO_PIN_14
#define RELAY2_GPIO_PORT GPIOG
#define RELAY2_GPIO_PIN  GPIO_PIN_15

#define RELAY1_GPIO_CLK_ENABLE() do{ __HAL_RCC_GPIOG_CLK_ENABLE(); }while(0)
#define RELAY2_GPIO_CLK_ENABLE() do{ __HAL_RCC_GPIOG_CLK_ENABLE(); }while(0)

#define RELAY1(x) do{ (x) ? \
    HAL_GPIO_WritePin(RELAY1_GPIO_PORT, RELAY1_GPIO_PIN, GPIO_PIN_RESET) : \
    HAL_GPIO_WritePin(RELAY1_GPIO_PORT, RELAY1_GPIO_PIN, GPIO_PIN_SET); }while(0)

#define RELAY2(x) do{ (x) ? \
    HAL_GPIO_WritePin(RELAY2_GPIO_PORT, RELAY2_GPIO_PIN, GPIO_PIN_RESET) : \
    HAL_GPIO_WritePin(RELAY2_GPIO_PORT, RELAY2_GPIO_PIN, GPIO_PIN_SET); }while(0)

void relay_init(void);

#endif

