/**
 ****************************************************************************************************
 * @file        lvgl_demo.c
 * @author      ??????????(ALIENTEK)
 * @version     V1.0
 * @date        2022-01-11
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
 
#include "lvgl_demo.h"
#include "FreeRTOS.h"
#include "task.h"
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include "LVGL/GUI_APP/lv_mainstart.h"
LV_FONT_DECLARE(myFont14)
LV_FONT_DECLARE(lv_font_simsun_16_cjk)
LV_FONT_DECLARE(myFont16)


/******************************************************************************************************/
/*FreeRTOS????*/

/* START_TASK ???? ????
 * ????: ?????? ????????? ??????? ????????
 */
#define START_TASK_PRIO     1           /* ????????? */
#define START_STK_SIZE      256         /* ?????????? */
TaskHandle_t StartTask_Handler;         /* ?????? */
void start_task(void *pvParameters);    /* ?????? */

/* LV_DEMO_TASK ???? ????
 * ????: ?????? ????????? ??????? ????????
 */
#define LV_DEMO_TASK_PRIO   2           /* ????????? */
#define LV_DEMO_STK_SIZE    2560        /* ?????????? */
TaskHandle_t LV_DEMOTask_Handler;       /* ?????? */
void lv_demo_task(void *pvParameters);  /* ?????? */


/******************************************************************************************************/

/**
 * @brief       lvgl_demo??????
 * @param       ??
 * @retval      ??
 */
void lvgl_demo(void)
{
    lv_init();                                          /* lvgl??????? */
    lv_port_disp_init();                                /* lvgl??????????,????lv_init()????? */
    lv_port_indev_init();                               /* lvgl??????????,????lv_init()????? */
    lv_theme_default_init(lv_disp_get_default(), lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_GREY), 0, &myFont14);

    xTaskCreate((TaskFunction_t )start_task,            /* ?????? */
                (const char*    )"start_task",          /* ???????? */
                (uint16_t       )START_STK_SIZE,        /* ?????????? */
                (void*          )NULL,                  /* ???????????????? */
                (UBaseType_t    )START_TASK_PRIO,       /* ????????? */
                (TaskHandle_t*  )&StartTask_Handler);   /* ?????? */

    vTaskStartScheduler();                              /* ??????????? */
}

/**
 * @brief       start_task
 * @param       pvParameters : ???????(?????)
 * @retval      ??
 */
void start_task(void *pvParameters)
{
    printf("START TASK\r\n");
    taskENTER_CRITICAL();           /* ????????? */

    /* ????LVGL???? */
    xTaskCreate((TaskFunction_t )lv_demo_task,
                (const char*    )"lv_demo_task",
                (uint16_t       )LV_DEMO_STK_SIZE, 
                (void*          )NULL,
                (UBaseType_t    )LV_DEMO_TASK_PRIO,
                (TaskHandle_t*  )&LV_DEMOTask_Handler);


    lv_env_task_start();

    BaseType_t r_dht = xTaskCreate(dht_task, "dht_task", 96, NULL, 1, NULL);
    BaseType_t r_ds  = xTaskCreate(ds_task,  "ds_task",  96, NULL, 1, NULL);
    BaseType_t r_mq  = xTaskCreate(mq_task,  "mq_task",  128, NULL, 1, NULL);
    BaseType_t r_ls  = xTaskCreate(ls_task,  "ls_task",  128, NULL, 1, NULL);
    BaseType_t r_ur  = xTaskCreate(uart_report_task, "uart_task", 256, NULL, 1, NULL);
    BaseType_t r_uc  = xTaskCreate(uart_command_task, "uart_cmd", 256, NULL, 2, NULL);
    printf("TASK dht:%s ds:%s mq:%s ls:%s ur:%s uc:%s\r\n", 
        r_dht==pdPASS?"OK":"ERR", r_ds==pdPASS?"OK":"ERR", r_mq==pdPASS?"OK":"ERR", r_ls==pdPASS?"OK":"ERR", r_ur==pdPASS?"OK":"ERR", r_uc==pdPASS?"OK":"ERR");

    taskEXIT_CRITICAL();            /* ???????? */
    vTaskDelete(StartTask_Handler); /* ?????????? */
}

/**
 * @brief       LVGL????????
 * @param       pvParameters : ???????(?????)
 * @retval      ??
 */
void lv_demo_task(void *pvParameters)
{
    lv_mainstart();  /* ?????demo */
    lv_timer_create(lv_touch_task, 1000, NULL);
    
    while(1)
    {
        lv_timer_handler(); /* LVGL????? */
        vTaskDelay(5);
    }
}



