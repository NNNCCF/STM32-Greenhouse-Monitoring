/**
 ****************************************************************************************************
 * @file        lv_mainstart.c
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
 
#include "LVGL/GUI_APP/lv_mainstart.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/LED/led.h"
#include "./BSP/TOUCH/touch.h"
#include "./BSP/DHT11/dht11.h"
#include "./BSP/DS18B20/ds18b20.h"
#include "./BSP/RTC/rtc.h"
#include "./BSP/mq135/bsp_mq135.h"
#include "./BSP/TIMER/gtim.h"
#include "./BSP/UserPWM/UserPWM.h"
#include "./BSP/BEEP/beep.h"
#include "./BSP/RELAY/relay.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "FreeRTOS.h"
#include "task.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/sys/sys.h"
#include "./BSP/LSENS/lsens.h"
extern __IO uint32_t ADC_ConvertedValue;


LV_FONT_DECLARE(myFont14) \
LV_FONT_DECLARE(myFont24)
LV_FONT_DECLARE(lv_font_simsun_16_cjk)
LV_FONT_DECLARE(myFont16)

lv_obj_t * lv_touch_cont;
lv_timer_t *lv_touchtask;
lv_obj_t * main_scr;
lv_obj_t *label_dht11;
lv_obj_t *label_ds18b20;
lv_obj_t *label_time;
lv_obj_t *label_title;
lv_obj_t *panel_left;
lv_obj_t *panel_center;
lv_obj_t *panel_right;
lv_obj_t *label_mq135;
lv_obj_t *label_lsens;
lv_obj_t *label_fan;
lv_obj_t *label_light;
lv_obj_t *btn_set_time;
lv_obj_t *btn_status;
lv_obj_t *btn_host;
lv_obj_t *time_panel;
lv_obj_t *sb_hour;
lv_obj_t *sb_min;
lv_obj_t *sb_sec;
lv_obj_t *sb_year;
lv_obj_t *sb_month;
lv_obj_t *sb_date;
uint8_t env_init_done = 0;
uint8_t rtc_ready = 0;
uint8_t dht_ready = 0;
uint8_t ds_ready = 0;
uint8_t mq_ready = 0;
void lv_btn_back(lv_obj_t * parent);
TaskHandle_t ENVTask_Handler;
void env_task(void *pvParameters);
TaskHandle_t DHTTask_Handler;
TaskHandle_t DSTask_Handler;
TaskHandle_t MQTask_Handler;
TaskHandle_t UARTTask_Handler;
TaskHandle_t UARTCmdTask_Handler;
void dht_task(void *pvParameters);
void ds_task(void *pvParameters);
void mq_task(void *pvParameters);
void uart_report_task(void *pvParameters);
volatile int dht_temp_cache = -1;
volatile int dht_hum_cache = -1;
volatile int dht_valid_cache = 0;
volatile int ds_temp10_cache = -32768;
volatile int ds_valid_cache = 0;
volatile uint16_t mq_ppm_cache = 0;
volatile int mq_valid_cache = 0;
volatile uint8_t lsens_val_cache = 0;
volatile int lsens_valid_cache = 0;

// System Control Globals (????????????)
volatile uint8_t sys_auto_mode = 0;      // ?????????? (0: ???, 1: ???)
volatile uint8_t sys_alarm_mode = 0;     // ??????????? (0: ???, 1: ????)
volatile int sys_fan_duty = 0;           // ???????? (0-1000, ??? ARR)
volatile int sys_light_duty = 0;         // ??????? (0-1000, ??? ARR)
volatile int sys_relay1_state = 0;       // ?????1?? (?????)
volatile int sys_relay2_state = 0;       // ?????2?? (??????)

// Thresholds
int light_threshold = 40;
int temp_target = 28;
int humi_target = 55;
int temp_low_alarm = 18;
int temp_high_alarm = 30;
int humi_low_alarm = 45;
int humi_high_alarm = 65;
int temp_hyst = 1;
int humi_hyst = 2;
int ppm_high_alarm = 1200;

static lv_obj_t *cpu_label = NULL;

static void cpu_update_task(lv_timer_t *t)
{
    if(cpu_label) {
        uint32_t idle = lv_timer_get_idle();
        if(idle > 100) idle = 100;
        uint32_t cpu = 100 - idle;
        
        size_t free_heap = xPortGetFreeHeapSize();
        uint32_t mem = ((configTOTAL_HEAP_SIZE - free_heap) * 100) / configTOTAL_HEAP_SIZE;

        lv_label_set_text_fmt(cpu_label, "CPU: %d%%\nMEM: %d%%", cpu, mem);
        lv_obj_move_foreground(cpu_label);
    }
}

/**
 * @brief       ??????????
 * @param       event: ???
 * @retval      ??
 */
static void time_set_event(lv_event_t *e)
{
    settime_app_open(lv_touch_cont);
}

static void show_status_event(lv_event_t *e)
{
    state_app_open(lv_touch_cont);
}

static void show_auto_event(lv_event_t *e)
{
    auto_app_open(lv_touch_cont);
}


/**
 * @brief       ?????????????????????
 * @param       event: ???
 * @retval      ??
 */
static void lv_back_event(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    lv_obj_t * obj = lv_event_get_target(event);
    
    if (code == LV_EVENT_RELEASED)
    {
        lv_obj_t * scr = lv_obj_get_screen(obj);
        if(scr && scr != main_scr)
        {
            lv_scr_load(main_scr);
            lv_obj_del(scr);
        }
        else
        {
            lv_obj_del(lv_touch_cont);
            lv_timer_del(lv_touchtask);
            lv_mainstart();
        }
    }
}
/**
 * @brief       ??????????????
 * @param       parent:????
 * @retval      ??
 */
void lv_btn_back(lv_obj_t * parent)
{
    /* ???????????????? */
    static lv_style_t style;
    lv_style_init(&style);

    lv_style_set_radius(&style, 3);

    lv_style_set_bg_opa(&style, LV_OPA_100);
    lv_style_set_bg_color(&style, lv_palette_main(LV_PALETTE_BLUE));
    lv_style_set_bg_grad_color(&style, lv_palette_darken(LV_PALETTE_BLUE, 2));
    lv_style_set_bg_grad_dir(&style, LV_GRAD_DIR_NONE);

    lv_style_set_border_opa(&style, LV_OPA_40);
    lv_style_set_border_width(&style, 2);
    lv_style_set_border_color(&style, lv_palette_main(LV_PALETTE_GREY));

    lv_style_set_shadow_width(&style, 0);
    lv_style_set_shadow_color(&style, lv_palette_main(LV_PALETTE_GREY));
    lv_style_set_shadow_ofs_y(&style, 0);

    lv_style_set_outline_opa(&style, LV_OPA_COVER);
    lv_style_set_outline_color(&style, lv_palette_main(LV_PALETTE_BLUE));

    lv_style_set_text_color(&style, lv_color_white());
    lv_style_set_pad_all(&style, 10);

    

    lv_obj_t * btn1 = lv_btn_create(parent);
    lv_obj_remove_style_all(btn1);                          /* ??????????????? */
    lv_obj_add_style(btn1, &style, 0);
    lv_obj_set_style_anim_time(btn1, 0, LV_PART_MAIN);
    lv_obj_set_style_anim_time(btn1, 0, LV_PART_MAIN | LV_STATE_PRESSED);
    
    lv_obj_set_size(btn1, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(btn1,LV_ALIGN_TOP_LEFT,2,2);
    lv_obj_add_event_cb(btn1,lv_back_event,LV_EVENT_ALL,NULL);
    
    lv_obj_t * label = lv_label_create(btn1);
    lv_label_set_text_static(label, "\xE8\xBF\x94\xE5\x9B\x9E");
    lv_obj_set_style_text_font(label, &myFont14, 0);
    lv_obj_center(label);
}

/**
 * @brief       ??????????????????"RST"
 * @param       parent:????
 * @retval      ??
 */
void lv_load_draw_dialog(lv_obj_t *parent)
{
    // 1. ????????????????
    lcd_clear(WHITE); // ??????????????
    
    // ?????????????????????
    lv_coord_t scr_w = lv_obj_get_width(parent);
    lv_coord_t scr_h = lv_obj_get_height(parent);
    
    /* ---------------------------------------------------------
     * ?????????? (Header) - ?????????????????????????????
     * --------------------------------------------------------- */
    lv_obj_t * header_cont = lv_obj_create(parent);
    lv_obj_clear_flag(header_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(header_cont, LV_ALIGN_TOP_MID, 0, 5);
    lv_obj_set_size(header_cont, lv_pct(100), 50); // ???100%????50px
    lv_obj_set_style_bg_opa(header_cont, LV_OPA_TRANSP, 0); // ???????
    lv_obj_set_style_pad_all(header_cont, 5, 0);            // ??????
    lv_obj_set_style_border_width(header_cont, 0, 0);       // ??????
    lv_obj_set_flex_flow(header_cont, LV_FLEX_FLOW_ROW);    // ?????????
    lv_obj_set_flex_align(header_cont, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); // ???????????????

    // ???? (?????????????????Space Between????????????????????????Align)
    label_title = lv_label_create(header_cont);
    lv_label_set_text(label_title, "\xE5\x9F\xBA\xE4\xBA\x8ESTM32\x9A\x84\xE6\x99\xBA\xE8\x83\xBD\xE5\x86\x9C\xE4\xB8\x9A\xE5\xA4\xA7\xE6\xA3\x9A\xE7\x9B\x91\xE6\x8E\xA7\xE7\xB3\xBB\xE7\xBB\x9F\xE8\xAE\xBE\xE8\xAE\xA1");
    lv_obj_set_style_text_font(label_title, &myFont16, 0);
    
    // ??? (???)
    label_time = lv_label_create(header_cont);
    lv_label_set_text(label_time, "\xE6\x97\xB6\xE9\x97\xB4: --:--:--");
    lv_obj_set_style_text_font(label_time, &myFont16, 0);
    lv_obj_set_style_translate_y(label_time, -16, 0);

    /* ---------------------------------------------------------
     * ????????????? (Main Panels)
     * --------------------------------------------------------- */
    lv_coord_t margin = 10;
    // ???????????????? - ??????? - ????????? - ???
    lv_coord_t panels_h = (scr_h >= 480) ? 200 : 150; 

    lv_obj_t * panels_row = lv_obj_create(parent);
    lv_obj_set_size(panels_row, lv_pct(100), panels_h);
    // ??????? Header ??????????????? Align
    lv_obj_align_to(panels_row, header_cont, LV_ALIGN_OUT_BOTTOM_MID, 0, -22);
    
    lv_obj_set_style_bg_opa(panels_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_hor(panels_row, margin, 0); // ??????
    lv_obj_set_style_border_width(panels_row, 0, 0);
    
    // ??? Flex Row ????
    lv_obj_set_flex_flow(panels_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_gap(panels_row, 10, 0); // ?????????
    
    /* --- ???? (?????) --- */
    panel_left = lv_obj_create(panels_row);
    lv_obj_clear_flag(panel_left, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(panel_left, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_grow(panel_left, 1); // ?????????
    lv_obj_set_height(panel_left, lv_pct(100)); // ???????
    lv_obj_set_style_radius(panel_left, 8, 0);
    lv_obj_set_style_bg_color(panel_left, lv_palette_lighten(LV_PALETTE_BLUE, 4), 0); // ???????????
    lv_obj_set_style_pad_all(panel_left, 10, 0);
    // ??????????????????????????
    lv_obj_set_flex_flow(panel_left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(panel_left, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    label_dht11 = lv_label_create(panel_left);
    lv_obj_set_width(label_dht11, lv_pct(100));
    lv_label_set_long_mode(label_dht11, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(label_dht11, LV_TEXT_ALIGN_LEFT, 0);
    // ????????????????????????????????
    lv_label_set_text(label_dht11, "DHT11:\n\xE6\xB8\xA9: --\xC2\xB0C\n\xE6\xB9\xBF: --%"); 
    lv_obj_set_style_text_font(label_dht11, &myFont14, 0);
    
    label_ds18b20 = lv_label_create(panel_left);
    lv_obj_set_width(label_ds18b20, lv_pct(100));
    lv_label_set_long_mode(label_ds18b20, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(label_ds18b20, LV_TEXT_ALIGN_LEFT, 0);
    lv_label_set_text(label_ds18b20, "DS18B20:\n--.-\xC2\xB0C");
    lv_obj_set_style_text_font(label_ds18b20, &myFont14, 0);

    /* --- ????? (????????) --- */
    panel_center = lv_obj_create(panels_row);
    lv_obj_clear_flag(panel_center, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(panel_center, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_grow(panel_center, 1);
    lv_obj_set_height(panel_center, lv_pct(100));
    lv_obj_set_style_radius(panel_center, 8, 0);
    lv_obj_set_style_bg_color(panel_center, lv_palette_lighten(LV_PALETTE_GREY, 3), 0);
    lv_obj_set_style_pad_all(panel_center, 10, 0);
    // ??????????????
    lv_obj_set_flex_flow(panel_center, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(panel_center, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    label_mq135 = lv_label_create(panel_center);
    lv_obj_set_width(label_mq135, lv_pct(100));
    lv_label_set_long_mode(label_mq135, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(label_mq135, &myFont14, 0);
    lv_label_set_text(label_mq135, "MQ135\n-- ppm");
    lv_obj_set_style_text_align(label_mq135, LV_TEXT_ALIGN_CENTER, 0);

    label_lsens = lv_label_create(panel_center);
    lv_obj_set_width(label_lsens, lv_pct(100));
    lv_label_set_long_mode(label_lsens, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(label_lsens, &myFont14, 0);
    lv_label_set_text(label_lsens, "\xE5\x85\x89\xE6\x95\x8F\n--%");
    lv_obj_set_style_text_align(label_lsens, LV_TEXT_ALIGN_CENTER, 0);

    /* --- ?????? (panel_right) --- */
    panel_right = lv_obj_create(panels_row);
    lv_obj_clear_flag(panel_right, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(panel_right, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_grow(panel_right, 1);
    lv_obj_set_height(panel_right, lv_pct(100));
    lv_obj_set_style_radius(panel_right, 8, 0);
    lv_obj_set_style_bg_color(panel_right, lv_palette_lighten(LV_PALETTE_YELLOW, 1), 0);
    lv_obj_set_style_pad_all(panel_right, 8, 0);
    lv_obj_set_flex_flow(panel_right, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(panel_right, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_gap(panel_right, 8, 0);

    // ????????1??"????????"
    lv_obj_t * label_fan_title = lv_label_create(panel_right);
    lv_obj_set_style_text_font(label_fan_title, &myFont14, 0);
    lv_label_set_text(label_fan_title, "\xE9\xA3\x8E\xE6\x89\x87\xE5\x8D\xA0\xE7\xA9\xBA:");
    lv_obj_set_width(label_fan_title, lv_pct(100));
    lv_label_set_long_mode(label_fan_title, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(label_fan_title, LV_TEXT_ALIGN_LEFT, 0);

    // ?????????2??"--%"
    label_fan = lv_label_create(panel_right);
    lv_obj_set_width(label_fan, lv_pct(100));
    lv_label_set_long_mode(label_fan, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(label_fan, &myFont14, 0);
    lv_label_set_text(label_fan, "--%");
    lv_obj_set_style_text_align(label_fan, LV_TEXT_ALIGN_LEFT, 0);

    // ??????????????????
    lv_obj_t * label_light_title = lv_label_create(panel_right);
    lv_obj_set_style_text_font(label_light_title, &myFont14, 0);
    lv_label_set_text(label_light_title, "\xE7\x81\xAF\xE5\x85\x89\xE5\x8D\xA0\xE7\xA9\xBA:");
    lv_obj_set_width(label_light_title, lv_pct(100));
    lv_label_set_long_mode(label_light_title, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(label_light_title, LV_TEXT_ALIGN_LEFT, 0);

    // ???????????????? "--%"
    label_light = lv_label_create(panel_right);
    lv_obj_set_width(label_light, lv_pct(100));
    lv_label_set_long_mode(label_light, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(label_light, &myFont14, 0);
    lv_label_set_text(label_light, "--%");
    lv_obj_set_style_text_align(label_light, LV_TEXT_ALIGN_LEFT, 0);

    /* ---------------------------------------------------------
     * ???????? (Footer)
     * --------------------------------------------------------- */
    lv_obj_t * btn_row = lv_obj_create(parent);
    lv_obj_clear_flag(btn_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(btn_row, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_size(btn_row, lv_pct(100), 60);
    // ???????
    lv_obj_align(btn_row, LV_ALIGN_BOTTOM_MID, 0, 17); 
    lv_obj_set_style_bg_opa(btn_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_row, 0, 0);
    lv_obj_set_style_pad_hor(btn_row, margin, 0);
    
    lv_obj_set_flex_flow(btn_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_gap(btn_row, 20, 0); // ????????????
    lv_obj_set_flex_align(btn_row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // ??????????????????
    #define CREATE_BTN(obj, text, event) do { \
        obj = lv_btn_create(btn_row); \
        lv_obj_set_height(obj, 40); \
        lv_obj_set_flex_grow(obj, 1); \
        lv_obj_add_event_cb(obj, event, LV_EVENT_CLICKED, NULL); \
        lv_obj_t * l = lv_label_create(obj); \
        lv_label_set_text(l, text); \
        lv_obj_set_style_text_font(l, &myFont14, 0); \
        lv_obj_set_width(l, lv_pct(100)); \
        lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP); \
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0); \
        lv_obj_center(l); \
    } while(0)

    CREATE_BTN(btn_status, "\xE7\x8A\xB6\xE6\x80\x81\xE8\xAF\xA6\xE6\x83\x85", show_status_event);
    CREATE_BTN(btn_host, "\xE8\x87\xAA\xE5\x8A\xA8\xE6\x8E\xA7\xE5\x88\xB6", show_auto_event);
    CREATE_BTN(btn_set_time, "\xE8\xB0\x83\xE6\x95\xB4\xE6\x97\xB6\xE9\x97\xB4", time_set_event);
}

/**
 * @brief       ????????????????
 * @param       ??
 * @retval      ??
 */
void lv_ctp_test(void){}

/**
 * @brief       ????????????????
 * @param       ??
 * @retval      ??
 */
void lv_rtp_test(void){}

/**
 * @brief       ?????????
 * @param       task????????????
 * @retval      ??
 */
void lv_touch_task(lv_timer_t *task)
{
    lv_touchtask = task;
    rtc_get_time();
    {
        char tbuf[64];
        sprintf(tbuf,"\xE6\x97\xB6\xE9\x97\xB4: %04d-%02d-%02d %02d:%02d:%02d",calendar.year,calendar.month,calendar.date,calendar.hour,calendar.min,calendar.sec);
        lv_label_set_text(label_time, tbuf);
    }

    {
        if(1)
        {
            char buf[48];
            sprintf(buf,"DHT11 \xE6\xB8\xA9\xE5\xBA\xA6: %d\xC2\xB0C  \xE6\xB9\xBF\xE5\xBA\xA6: %d%%", dht_temp_cache, dht_hum_cache);
            lv_label_set_text(label_dht11, buf);
        }
        else
        {
            lv_label_set_text(label_dht11, "DHT11\n--\xC2\xB0C\n--%");
        }
    }

    {
        char sbuf[64];
        if(ds_valid_cache)
        {
            float tval = ds_temp10_cache / 10.0f;
            sprintf(sbuf,"DS18B20 \xE6\xB8\xA9\xE5\xBA\xA6: \n%.1f\xC2\xB0C", tval);
        }
        else
        {
            sprintf(sbuf,"DS18B20\n--.-\xC2\xB0C");
        }
        lv_label_set_text(label_ds18b20, sbuf);
    }

    {
        char mbuf[48];
        sprintf(mbuf, "MQ135\n%u ppm", (unsigned)mq_ppm_cache);
        if(label_mq135) lv_label_set_text(label_mq135, mbuf);
    }

    {
        char lbuf[32];
        if(lsens_valid_cache) sprintf(lbuf, "\xE5\x85\x89\xE6\x95\x8F\n%u%%", (unsigned)lsens_val_cache);
        else sprintf(lbuf, "\xE5\x85\x89\xE6\x95\x8F\n--%");
        if(label_lsens) lv_label_set_text(label_lsens, lbuf);
    }

    uint32_t arr_light = GTIM_TIMX_PWM->ARR;
    uint32_t ccr_light = GTIM_TIMX_PWM_CHY_CCRX;
    float duty_light = arr_light ? (ccr_light * 100.0f / (float)arr_light) : 0.0f;
    char fbuf[48];
    sprintf(fbuf," %.0f%%", duty_light);
    if(label_light) lv_label_set_text(label_light, fbuf);

    uint32_t arr_fan = FAN_TIM->ARR;
    uint32_t ccr_fan = FAN_TIM_CCRX;
    float duty_fan = arr_fan ? (ccr_fan * 100.0f / (float)arr_fan) : 0.0f;
    char fbuf2[48];
    sprintf(fbuf2," %.0f%%", duty_fan);
    if(label_fan) lv_label_set_text(label_fan, fbuf2);
}

/**
 * @brief       ????????????????
 * @param       ??
 * @retval      ??
 */
void lv_mainstart(void)
{
    main_scr = lv_scr_act();
    lv_touch_cont = lv_obj_create(lv_scr_act());
    lv_obj_set_size(lv_touch_cont,lv_obj_get_width(lv_scr_act()),lv_obj_get_height(lv_scr_act()));
    lv_obj_clear_flag(lv_touch_cont,LV_OBJ_FLAG_SCROLLABLE);
    lv_load_draw_dialog(lv_touch_cont);

    cpu_label = lv_label_create(lv_layer_top());
    lv_label_set_text(cpu_label, "CPU: 0%\nMEM: 0%");
    lv_obj_set_style_text_color(cpu_label, lv_color_black(), 0);
    lv_obj_set_style_bg_color(cpu_label, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(cpu_label, LV_OPA_50, 0);
    lv_obj_align(cpu_label, LV_ALIGN_TOP_LEFT, 3, 3);
    lv_timer_create(cpu_update_task, 1000, NULL);
}

TaskHandle_t SysControlTask_Handler;
void sys_control_task(void *pvParameters);

void lv_env_task_start(void)
{
    if(env_init_done) return;

    rtc_init();
    rtc_ready = 1;
    dht11_init();
    dht_ready = 1;
    ds18b20_init();
    ds_ready = 1;
    MQ135_Init();
    mq_ready = 1;
    gtim_timx_pwm_chy_init(999,71);
    UserPWM_Init(FAN_TIM, FAN_CH, FAN_GPIO, FAN_PIN, 1000-1, 72-1);
    env_init_done = 1;

    xTaskCreate(sys_control_task, "sys_ctrl", 128, NULL, 2, &SysControlTask_Handler);
}
void dht_task(void *pvParameters)
{
    while(1)
    {
        static uint8_t fail = 0;
        uint8_t t=0,h=0;
        if(dht11_read_data(&t, &h) == 0)
        {
            dht_temp_cache = (int)t;
            dht_hum_cache = (int)h;
            dht_valid_cache = 1;
            fail = 0;
        }
        else
        {
            if(++fail >= 5)
            {
                dht11_init();
                fail = 0;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
void ds_task(void *pvParameters)
{
    uint8_t fail = 0;
    for(;;)
    {
        taskENTER_CRITICAL();
        short t10 = ds18b20_get_temperature();
        taskEXIT_CRITICAL();
        if(t10 > -550 && t10 < 1250)
        {
            ds_temp10_cache = (int)t10;
            ds_valid_cache = 1;
            fail = 0;
        }
        else
        {
            ds_valid_cache = 0;
            if(++fail >= 5)
            {
                ds18b20_init();
                fail = 0;
            }
        }
        (void)0;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
void mq_task(void *pvParameters)
{
    for(;;)
    {
        uint16_t ppm = MQ135_Get_PPM();
        mq_ppm_cache = ppm;
        mq_valid_cache = 1;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void ls_task(void *pvParameters)
{
    for(;;)
    {
        uint8_t v = lsens_get_val();
        lsens_val_cache = v;
        lsens_valid_cache = 1;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void uart_report_task(void *pvParameters)
{
    for(;;)
    {
        rtc_get_time();
        printf("TIME: %04d-%02d-%02d %02d:%02d:%02d\r\n", (int)calendar.year, (int)calendar.month, (int)calendar.date, (int)calendar.hour, (int)calendar.min, (int)calendar.sec);
        if(dht_valid_cache)
        {
            printf("DHT11: T=%dC H=%d%%\r\n", dht_temp_cache, dht_hum_cache);
        }
        else
        {
            printf("DHT11: T=--C H=--%%\r\n");
        }
        if(ds_valid_cache)
        {
            float tval = ds_temp10_cache / 10.0f;
            printf("DS18B20: T=%.1fC\r\n", tval);
        }
        else
        {
            printf("DS18B20: T=--.-C\r\n");
        }
        if(mq_valid_cache)
        {
            printf("MQ135: PPM=%u\r\n", (unsigned)mq_ppm_cache);
        }
        else
        {
            printf("MQ135: PPM=--\r\n");
        }
        if(lsens_valid_cache)
        {
            printf("LIGHT: %u%%\r\n", (unsigned)lsens_val_cache);
        }
        else
        {
            printf("LIGHT: --%%\r\n");
        }
        {
            uint32_t arr_f = FAN_TIM->ARR; uint32_t ccr_f = FAN_TIM_CCRX;
            int fan_pct = arr_f ? (int)((ccr_f * 100) / (int)arr_f) : 0;
            if(fan_pct < 0) fan_pct = 0; if(fan_pct > 100) fan_pct = 100;
            printf("FAN: %d%%\r\n", fan_pct);
        }
        
        // Report Thresholds
        printf("TH: T=%d H=%d L=%d P=%d\r\n", temp_target, humi_target, light_threshold, ppm_high_alarm);
        
        {
            uint32_t arr_l = GTIM_TIMX_PWM->ARR; uint32_t ccr_l = GTIM_TIMX_PWM_CHY_CCRX;
            int lamp_pct = arr_l ? (int)((ccr_l * 100) / (int)arr_l) : 0;
            if(lamp_pct < 0) lamp_pct = 0; if(lamp_pct > 100) lamp_pct = 100;
            printf("LAMP: %d%%\r\n", lamp_pct);
        }
        printf("RELAY1: %s\r\n", sys_relay1_state ? "ON" : "OFF");
        printf("RELAY2: %s\r\n", sys_relay2_state ? "ON" : "OFF");
        printf("AUTO: %s\r\n", sys_auto_mode ? "ON" : "OFF");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void set_fan_percent(int percent)
{
    if(percent < 0) percent = 0; if(percent > 100) percent = 100;
    uint32_t arr = FAN_TIM->ARR; if(arr == 0) arr = 1000;
    int duty = (int)((arr * percent) / 100);
    if(duty < 0) duty = 0; if(duty > (int)arr) duty = (int)arr;
    FAN_TIM_CCRX = duty;
    sys_fan_duty = duty;
}

static void set_light_percent(int percent)
{
    if(percent < 0) percent = 0; if(percent > 100) percent = 100;
    uint32_t arr = GTIM_TIMX_PWM->ARR; if(arr == 0) arr = 1000;
    int duty = (int)((arr * percent) / 100);
    if(duty < 0) duty = 0; if(duty > (int)arr) duty = (int)arr;
    GTIM_TIMX_PWM_CHY_CCRX = duty;
    sys_light_duty = duty;
}

static int parse_int_range(const char *s, int *out, int minv, int maxv)
{
    int v = -1; if(sscanf(s, "%d", &v) == 1){ if(v < minv) v = minv; if(v > maxv) v = maxv; *out = v; return 1; } return 0;
}

static int parse_time_ymdhms(const char *s, int *y, int *mo, int *d, int *h, int *mi, int *se)
{
    int yy, mm, dd, hh, m2, s2;
    if(sscanf(s, "%d-%d-%d %d:%d:%d", &yy, &mm, &dd, &hh, &m2, &s2) == 6)
    {
        if(yy < 2000 || yy > 2099) return 0;
        if(mm < 1 || mm > 12) return 0;
        if(dd < 1 || dd > 31) return 0;
        if(hh < 0 || hh > 23) return 0;
        if(m2 < 0 || m2 > 59) return 0;
        if(s2 < 0 || s2 > 59) return 0;
        *y = yy; *mo = mm; *d = dd; *h = hh; *mi = m2; *se = s2;
        return 1;
    }
    return 0;
}

static int parse_time_any(const char *s, int *y, int *mo, int *d, int *h, int *mi, int *se)
{
    if(parse_time_ymdhms(s, y, mo, d, h, mi, se)) return 1;
    {
        int yy, mm, dd, hh, m2, s2;
        if(sscanf(s, "%d/%d/%d %d:%d:%d", &yy, &mm, &dd, &hh, &m2, &s2) == 6)
        {
            if(yy < 2000 || yy > 2099) return 0;
            if(mm < 1 || mm > 12) return 0;
            if(dd < 1 || dd > 31) return 0;
            if(hh < 0 || hh > 23) return 0;
            if(m2 < 0 || m2 > 59) return 0;
            if(s2 < 0 || s2 > 59) return 0;
            *y = yy; *mo = mm; *d = dd; *h = hh; *mi = m2; *se = s2;
            return 1;
        }
    }
    {
        int yy, mm, dd, hh, m2, s2;
        if(sscanf(s, "%d-%d-%dT%d:%d:%d", &yy, &mm, &dd, &hh, &m2, &s2) == 6)
        {
            if(yy < 2000 || yy > 2099) return 0;
            if(mm < 1 || mm > 12) return 0;
            if(dd < 1 || dd > 31) return 0;
            if(hh < 0 || hh > 23) return 0;
            if(m2 < 0 || m2 > 59) return 0;
            if(s2 < 0 || s2 > 59) return 0;
            *y = yy; *mo = mm; *d = dd; *h = hh; *mi = m2; *se = s2;
            return 1;
        }
    }
    return 0;
}

void uart_command_task(void *pvParameters)
{
    printf("UART CMD TASK START\r\n");
    static uint16_t prev_len = 0;
    static int stable_cnt = 0;
    for(;;)
    {
        if((g_usart_rx_sta & 0x8000) == 0)
        {
            uint16_t l2 = g_usart_rx_sta & 0x3FFF;
            if(l2 > 0)
            {
                if(l2 == prev_len) { if(stable_cnt < 3) stable_cnt++; }
                else { stable_cnt = 0; prev_len = l2; }
                if(stable_cnt >= 2) { g_usart_rx_sta |= 0x8000; stable_cnt = 0; }
            }
            else { prev_len = 0; stable_cnt = 0; }
        }
        if(g_usart_rx_sta & 0x8000)
        {
            char line[256];
            uint16_t len = 0;
            sys_intx_disable();
            if(g_usart_rx_sta & 0x8000)
            {
                len = g_usart_rx_sta & 0x3FFF;
                if(len >= sizeof(line)) len = sizeof(line) - 1;
                for(uint16_t i=0;i<len;i++) line[i] = (char)g_usart_rx_buf[i];
                line[len] = '\0';
                g_usart_rx_sta = 0;
            }
            sys_intx_enable();
            if(len == 0) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
            for(int i=0;i<(int)len;i++){ if(line[i]=='\r'||line[i]=='\n'){ line[i]='\0'; break; } }
            char *p0 = line;
            while(*p0==' '||*p0=='\t') ++p0;
            if(p0[0]=='\0'){ vTaskDelay(pdMS_TO_TICKS(10)); continue; }

            char uline[256];
            size_t lp = strlen(p0);
            if(lp >= sizeof(uline)) lp = sizeof(uline)-1;
            for(size_t i=0;i<lp;i++) uline[i] = (char)toupper((unsigned char)p0[i]);
            uline[lp] = '\0';

            if(strncmp(uline, "AUTO", 4)==0)
            {
                const char *p = uline + 4; while(*p==' '||*p=='\t'||*p=='=') ++p;
                if(strncmp(p, "ON", 2)==0){ sys_auto_mode = 1; printf("OK AUTO=ON\r\n"); }
                else if(strncmp(p, "OFF", 3)==0){ sys_auto_mode = 0; stop_auto_control(); printf("OK AUTO=OFF\r\n"); }
                else { printf("ERR AUTO\r\n"); }
            }
            else if(strncmp(uline, "SET TH", 6)==0)
            {
                const char *p = uline + 6;
                int t = -1, h = -1, l = -1, ppm = -1;
                char *ptr;

                ptr = strstr(p, "T="); if(ptr) parse_int_range(ptr+2, &t, 0, 100);
                ptr = strstr(p, "H="); if(ptr) parse_int_range(ptr+2, &h, 0, 100);
                ptr = strstr(p, "L="); if(ptr) parse_int_range(ptr+2, &l, 0, 100); 
                ptr = strstr(p, "P="); if(ptr) parse_int_range(ptr+2, &ppm, 0, 10000);

                if(t >= 0) temp_target = t;
                if(h >= 0) humi_target = h;
                if(l >= 0) light_threshold = l;
                if(ppm >= 0) ppm_high_alarm = ppm;
                
                printf("OK TH SET\r\n");
            }
            else if(strncmp(uline, "SET FAN", 7)==0 || strncmp(uline, "FAN", 3)==0)
            {
                const char *p = (strncmp(uline, "SET FAN", 7)==0) ? (p0 + 7) : (p0 + 3);
                while(*p==' '||*p=='\t'||*p=='=') ++p; int pct;
                if(parse_int_range(p, &pct, 0, 100))
                {
                    sys_auto_mode = 0;
                    set_fan_percent(pct);
                    printf("OK FAN=%d%%\r\n", pct);
                }
                else printf("ERR FAN\r\n");
            }
            else if(strncmp(uline, "SET LIGHT", 9)==0 || strncmp(uline, "LIGHT", 5)==0)
            {
                const char *p = (strncmp(uline, "SET LIGHT", 9)==0) ? (p0 + 9) : (p0 + 5);
                while(*p==' '||*p=='\t'||*p=='=') ++p; int pct;
                if(parse_int_range(p, &pct, 0, 100))
                {
                    sys_auto_mode = 0;
                    set_light_percent(pct);
                    printf("OK LIGHT=%d%%\r\n", pct);
                }
                else printf("ERR LIGHT\r\n");
            }
            else if(strncmp(uline, "RELAY1", 6)==0 || strncmp(uline, "RELAY2", 6)==0)
            {
                int idx = (uline[5] == '2') ? 2 : 1;
                const char *p = uline + 6; while(*p==' '||*p=='\t'||*p=='=') ++p;
                if(strncmp(p, "ON", 2)==0)
                {
                    sys_auto_mode = 0;
                    if(idx == 1){ RELAY1(1); sys_relay1_state = 1; }
                    else { RELAY2(1); sys_relay2_state = 1; }
                    printf("OK RELAY%d=ON\r\n", idx);
                }
                else if(strncmp(p, "OFF", 3)==0)
                {
                    sys_auto_mode = 0;
                    if(idx == 1){ RELAY1(0); sys_relay1_state = 0; }
                    else { RELAY2(0); sys_relay2_state = 0; }
                    printf("OK RELAY%d=OFF\r\n", idx);
                }
                else
                {
                    printf("ERR RELAY\r\n");
                }
            }
            else if(strncmp(uline, "SET TIME", 8)==0 || strncmp(uline, "SETTIME", 7)==0 || strncmp(uline, "TIME", 4)==0)
            {
                const char *p = (strncmp(uline, "SET TIME", 8)==0) ? (p0 + 8) : (strncmp(uline, "SETTIME", 7)==0 ? (p0 + 7) : (p0 + 4));
                while(*p==' '||*p=='\t'||*p=='=') ++p;
                int yy, mm, dd, hh, mi, ss;
                if(parse_time_any(p, &yy, &mm, &dd, &hh, &mi, &ss))
                {
                    if(rtc_set_time((uint16_t)yy, (uint8_t)mm, (uint8_t)dd, (uint8_t)hh, (uint8_t)mi, (uint8_t)ss) == 0)
                    {
                        printf("OK TIME=%04d-%02d-%02d %02d:%02d:%02d\r\n", yy, mm, dd, hh, mi, ss);
                    }
                    else
                    {
                        printf("ERR TIME\r\n");
                    }
                }
                else printf("ERR TIME\r\n");
            }
            else
            {
                printf("ERR CMD\r\n");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void sys_control_task(void *pvParameters)
{
    for(;;)
    {
        sys_control_step();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void sys_control_step(void)
{
    if(sys_auto_mode)
    {
        int current_temp = dht_temp_cache;
        int current_humi = dht_hum_cache;
        int fan_d = 0;
        int current_light_val = lsens_val_cache;

        // 1. Temperature & Humidity Control (Relays)
        if(dht_valid_cache)
        {
            // Heater Control (Relay 2): Low Temp -> ON
            int th = temp_target - temp_hyst;
            if(current_temp < th){ RELAY2(1); sys_relay2_state = 1; }
            else if(current_temp > temp_target){ RELAY2(0); sys_relay2_state = 0; }

            // Humidifier Control (Relay 1): Low Humi -> ON
            int hh = humi_target - humi_hyst;
            if(current_humi < hh){ RELAY1(1); sys_relay1_state = 1; }
            else if(current_humi > humi_target){ RELAY1(0); sys_relay1_state = 0; }
        }

        // 2. Fan Control (Linked to Temp and MQ)
        uint32_t arr_f = FAN_TIM->ARR; if(arr_f == 0) arr_f = 1000;
        int fan_needed = 0;

        if(dht_valid_cache)
        {
            // Cooling: Temp > Target + Hyst -> Fan ON
            if(current_temp > (temp_target + temp_hyst)) fan_needed = 1;
        }
        if(mq_valid_cache)
        {
            // Air Quality: PPM > High Alarm -> Fan ON
            if((int)mq_ppm_cache > ppm_high_alarm) fan_needed = 1;
        }

        if(fan_needed) fan_d = (int)arr_f; 
        else fan_d = 0;

        FAN_TIM_CCRX = fan_d;
        sys_fan_duty = fan_d;

        // 3. Light Control (PWM)
        // Dark -> Light ON (PWM Control)
        if(current_light_val < light_threshold) 
        { 
            set_light_percent(80); // Turn ON Light (80% brightness)
        }
        else 
        { 
            set_light_percent(0);  // Turn OFF Light
        }

        // 4. Alarm System
        if(sys_alarm_mode)
        {
            int alarm = 0;
            if(dht_valid_cache)
            {
                if(current_temp < temp_low_alarm || current_temp > temp_high_alarm) alarm = 1;
                if(current_humi < humi_low_alarm || current_humi > humi_high_alarm) alarm = 1;
            }
            if(mq_valid_cache && (int)mq_ppm_cache > ppm_high_alarm) alarm = 1;
            BEEP(alarm);
        }
        else
        {
            BEEP(0);
        }
    }
}
