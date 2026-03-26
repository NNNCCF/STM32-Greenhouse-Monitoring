/**
 ****************************************************************************************************
 * @file        lv_mainstart.h
 * @author      ??????????(ALIENTEK)
 * @version     V1.0
 * @date        2022-03-23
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
 
#ifndef __LV_MAINSTART_H
#define __LV_MAINSTART_H

#include <stdint.h>
#include "lvgl.h"

void lv_mainstart(void);
void lv_env_task_start(void);
extern uint8_t env_init_done;
void lv_touch_task(lv_timer_t *task);
void dht_task(void *pvParameters);
void ds_task(void *pvParameters);
void mq_task(void *pvParameters);
void uart_report_task(void *pvParameters);
void uart_command_task(void *pvParameters);
void ls_task(void *pvParameters);
void state_app_open(lv_obj_t *parent);
void link_app_open(lv_obj_t *parent);
void settime_app_open(lv_obj_t *parent);
void auto_app_open(lv_obj_t *parent);
void lv_btn_back(lv_obj_t * parent);
extern lv_obj_t * main_scr;
extern volatile int dht_temp_cache;
extern volatile int dht_hum_cache;
extern volatile int dht_valid_cache;
extern volatile int ds_temp10_cache;
extern volatile int ds_valid_cache;
extern volatile uint16_t mq_ppm_cache;
extern volatile int mq_valid_cache;
extern volatile uint8_t lsens_val_cache;
extern volatile int lsens_valid_cache;

// System Control Globals (Synchronized State)
extern volatile uint8_t sys_auto_mode;
extern volatile uint8_t sys_alarm_mode;
extern volatile int sys_fan_duty;
extern volatile int sys_light_duty;
extern volatile int sys_relay1_state;
extern volatile int sys_relay2_state;

// Auto mode thresholds
extern int temp_low_alarm;
extern int temp_high_alarm;
extern int humi_low_alarm;
extern int humi_high_alarm;
extern int temp_hyst;
extern int humi_hyst;
extern int light_threshold;
extern int ppm_high_alarm;
extern int temp_target;
extern int humi_target;
 
void sys_control_step(void);
void stop_auto_control(void);

#endif
