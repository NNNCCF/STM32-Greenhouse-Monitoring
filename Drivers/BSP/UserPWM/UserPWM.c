#include "UserPWM.h"
#include "stm32f1xx_hal.h"

// Helper to enable TIM clock
static void UserPWM_EnableTIMClock(TIM_TypeDef *TIMx) {
    if(TIMx == TIM1) __HAL_RCC_TIM1_CLK_ENABLE();
    else if(TIMx == TIM2) __HAL_RCC_TIM2_CLK_ENABLE();
    else if(TIMx == TIM3) __HAL_RCC_TIM3_CLK_ENABLE();
    else if(TIMx == TIM4) __HAL_RCC_TIM4_CLK_ENABLE();
    #ifdef TIM5
    else if(TIMx == TIM5) __HAL_RCC_TIM5_CLK_ENABLE();
    #endif
    #ifdef TIM8
    else if(TIMx == TIM8) __HAL_RCC_TIM8_CLK_ENABLE();
    #endif
}

// Helper to enable GPIO clock
static void UserPWM_EnableGPIOClock(GPIO_TypeDef *GPIOx) {
    if(GPIOx == GPIOA) __HAL_RCC_GPIOA_CLK_ENABLE();
    else if(GPIOx == GPIOB) __HAL_RCC_GPIOB_CLK_ENABLE();
    else if(GPIOx == GPIOC) __HAL_RCC_GPIOC_CLK_ENABLE();
    else if(GPIOx == GPIOD) __HAL_RCC_GPIOD_CLK_ENABLE();
    else if(GPIOx == GPIOE) __HAL_RCC_GPIOE_CLK_ENABLE();
    #ifdef GPIOF
    else if(GPIOx == GPIOF) __HAL_RCC_GPIOF_CLK_ENABLE();
    #endif
    #ifdef GPIOG
    else if(GPIOx == GPIOG) __HAL_RCC_GPIOG_CLK_ENABLE();
    #endif
}

void UserPWM_Init(TIM_TypeDef *TIMx, uint32_t Channel, GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint16_t arr, uint16_t psc)
{
    TIM_HandleTypeDef htim = {0};
    TIM_OC_InitTypeDef sConfigOC = {0};
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 1. Enable Clocks
    UserPWM_EnableTIMClock(TIMx);
    UserPWM_EnableGPIOClock(GPIOx);

    if(TIMx == TIM2 && Channel == TIM_CHANNEL_2 && GPIOx == GPIOB && GPIO_Pin == GPIO_PIN_3) {
        __HAL_RCC_AFIO_CLK_ENABLE();
        __HAL_AFIO_REMAP_TIM2_ENABLE();
        __HAL_AFIO_REMAP_SWJ_NOJTAG();
    }

    // 2. Init GPIO
    GPIO_InitStruct.Pin = GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);

    // 3. Init TIM Base
    htim.Instance = TIMx;
    htim.Init.Prescaler = psc;
    htim.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim.Init.Period = arr;
    htim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_PWM_Init(&htim);

    // 4. Config Channel
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim, &sConfigOC, Channel);

    // 5. Start PWM
    HAL_TIM_PWM_Start(&htim, Channel);
}

void UserPWM_SetDuty(TIM_TypeDef *TIMx, uint32_t Channel, uint16_t duty)
{
    switch(Channel)
    {
        case TIM_CHANNEL_1: TIMx->CCR1 = duty; break;
        case TIM_CHANNEL_2: TIMx->CCR2 = duty; break;
        case TIM_CHANNEL_3: TIMx->CCR3 = duty; break;
        case TIM_CHANNEL_4: TIMx->CCR4 = duty; break;
    }
}
