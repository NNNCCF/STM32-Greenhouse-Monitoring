#ifndef __USER_PWM_H
#define __USER_PWM_H

#include "./SYSTEM/sys/sys.h"

#define FAN_TIM      TIM2
#define FAN_CH       TIM_CHANNEL_2
#define FAN_GPIO     GPIOA
#define FAN_PIN      GPIO_PIN_1
#define FAN_TIM_CCRX FAN_TIM->CCR2

/*
 * User PWM Driver
 * Allows initializing PWM on specific Timer, Channel, and Pin.
 */

void UserPWM_Init(TIM_TypeDef *TIMx, uint32_t Channel, GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint16_t arr, uint16_t psc);
void UserPWM_SetDuty(TIM_TypeDef *TIMx, uint32_t Channel, uint16_t duty);

#endif
