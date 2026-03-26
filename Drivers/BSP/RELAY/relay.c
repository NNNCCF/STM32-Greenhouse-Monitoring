#include "relay.h"

void relay_init(void)
{
    GPIO_InitTypeDef gpio_init_struct = {0};

    RELAY1_GPIO_CLK_ENABLE();
    RELAY2_GPIO_CLK_ENABLE();

    gpio_init_struct.Pin = RELAY1_GPIO_PIN | RELAY2_GPIO_PIN;
    gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_init_struct.Pull = GPIO_PULLUP;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(RELAY1_GPIO_PORT, &gpio_init_struct);

    RELAY1(0);
    RELAY2(0);
}

