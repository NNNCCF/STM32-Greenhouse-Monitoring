/**
 ****************************************************************************************************
 * @file        main.c
 * @author      ??????????(ALIENTEK)
 * @version     V1.4
 * @date        2022-01-04
 * @brief       LVGL ???? ???
 * @license     Copyright (c) 2020-2032, ??????????????????????
 ****************************************************************************************************
 * @attention
 *
 * ?????:??????? STM32F103??????
 * ???????:www.yuanzige.com
 * ???????:www.openedv.com
 * ??????:www.alientek.com
 * ??????:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./BSP/LED/led.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/KEY/key.h"
#include "./BSP/BEEP/beep.h"
#include "./BSP/SRAM/sram.h"
#include "./MALLOC/malloc.h"
#include "./BSP/TOUCH/touch.h"
#include "lvgl_demo.h"
#include "LVGL/GUI_APP/lv_mainstart.h"
#include "./BSP/RELAY/relay.h"
#include "./BSP/ds18b20/ds18b20.h"
#include "./BSP/RTC/rtc.h"
#include "./BSP/mq135/bsp_mq135.h"
#include "./BSP/TIMER/gtim.h"
#include "./BSP/UserPWM/UserPWM.h"
#include "./BSP/LSENS/lsens.h"



int main(void)
{
    HAL_Init();                         /* ?????HAL?? */
    sys_stm32_clock_init(RCC_PLL_MUL9); /* ???????, 72Mhz */
    delay_init(72);                     /* ???????? */
    usart_init(115200);                 /* ?????????115200 */
    led_init();                         /* ?????LED */
    relay_init();                       /* ?????PG14/PG15 ????? */
    beep_init();                        /* ??????????? */
    /* ???????????????? */
    BEEP(1);
    delay_ms(200);
    BEEP(0);
    delay_ms(200);
    /* ??????? */
    lcd_init();                         /* ?????LCD */
    key_init();      
    MQ135_Init();
	  dht11_init();
    ds18b20_init();
    rtc_init();
    lsens_init();
    
    gtim_timx_pwm_chy_init(999,71);
    UserPWM_Init(FAN_TIM, FAN_CH, FAN_GPIO, FAN_PIN, 1000-1, 72-1);
    GTIM_TIMX_PWM_CHY_CCRX = 0;
    sys_light_duty = 0;
    env_init_done = 1;
    tp_dev.init();                      /* ??????????? */
    my_mem_init(SRAMIN);                /* ????????SRAM???? */
    
    lvgl_demo();                        /* ????FreeRTOS???? */
}
