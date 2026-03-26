#include "LVGL/GUI_APP/lv_mainstart.h"
#include "lvgl.h"
#include "./BSP/DHT11/dht11.h"
#include "./BSP/DS18B20/ds18b20.h"
#include "./BSP/UserPWM/UserPWM.h"
#include "./BSP/LED/led.h"
#include "./BSP/BEEP/beep.h"
#include "./BSP/RELAY/relay.h"
#include "./BSP/TIMER/gtim.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

LV_FONT_DECLARE(myFont14)

// Auto Mode Variables (???????????????)
static lv_obj_t *auto_scr;         // ????????????
static lv_obj_t *sw_auto_mode;     // ?????????
static lv_obj_t *sw_alarm_enable;  // ??????????
static lv_obj_t *lbl_relay1;       // ?????1????? (?????)
static lv_obj_t *lbl_relay2;       // ?????2????? (??????)
static lv_obj_t *lbl_fan;          // ?????????
static lv_obj_t *lbl_light;        // ????????
static lv_timer_t *auto_task_timer;// ???????????
static lv_obj_t *sb_temp_target;
static lv_obj_t *sb_humi_target;
static lv_obj_t *sb_ppm_max;
static lv_obj_t *sb_light_min;
static lv_obj_t *btn_apply;

static void sw_auto_event_cb(lv_event_t *e);
static void sw_alarm_event_cb(lv_event_t *e);
static void btn_apply_event_cb(lv_event_t *e);
static void sb_dec_event_cb(lv_event_t *e);
static void sb_inc_event_cb(lv_event_t *e);
static lv_obj_t *add_spinbox_row(lv_obj_t *parent, const char *label_text, lv_obj_t **out_sb, int min, int max, int init, int plus_first);
static lv_obj_t *add_spinbox_item(lv_obj_t *parent, const char *text, lv_obj_t **out, int min, int max, int init);
static lv_obj_t *add_switch_item(lv_obj_t *parent, const char *text, lv_obj_t **out_sw, int initial_checked, lv_event_cb_t cb);
static lv_obj_t * create_spin_row(lv_obj_t * parent,
                                   const char * unit,
                                   int min,
                                   int max,
                                   int digits,
                                   int value,
                                   lv_coord_t x,
                                   lv_coord_t y);
static lv_obj_t *create_switch(lv_obj_t *parent, int initial_checked, lv_coord_t x, lv_coord_t y, lv_event_cb_t cb);
static lv_obj_t *create_spin_row_nolabel(lv_obj_t * parent, int min, int max, int digits, int value, lv_coord_t x, lv_coord_t y);
static lv_obj_t *create_spin_row_unit(lv_obj_t * parent, const char *unit, int min, int max, int digits, int value, lv_coord_t x, lv_coord_t y);
static void auto_control_step(void);
static void auto_control_timer_cb(lv_timer_t *t);
void stop_auto_control(void);

static char fan_text[24];          // ?????????????
static char light_text[24];        // ????????????
static char relay1_text[24];       // ?????1?????????
static char relay2_text[24];       // ?????2?????????

// Helper: Minimal Style (????????: ???????????)
// ????????????????????????????????
static void make_minimal(lv_obj_t *obj)
{
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_MOMENTUM | LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_transition(obj, NULL, 0);
}

// PWM Config (PWM ???????????)
#define FAN_TIM      TIM2
#define FAN_CH       TIM_CHANNEL_2
#define FAN_GPIO     GPIOA
#define FAN_PIN      GPIO_PIN_1


// UI Update Task (???????????)
// ????????? (1Hz), ???????????????????????
static void auto_ui_update_task(lv_timer_t *t)
{
    if(!auto_scr) return; // ?????????????????

    // Update Relay 1 Status (?????????????)
    if(lbl_relay1)
    {
        if(sys_relay1_state) sprintf(relay1_text, "\xE5\x8A\xA0\xE6\xB9\xBF\xE5\x99\xA8: \xE5\xBC\x80"); // ?????: ??
        else sprintf(relay1_text, "\xE5\x8A\xA0\xE6\xB9\xBF\xE5\x99\xA8: \xE5\x85\xB3"); // ?????: ??
        lv_label_set_text_static(lbl_relay1, relay1_text);
    }

    // Update Relay 2 Status (??????????????)
    if(lbl_relay2)
    {
        if(sys_relay2_state) sprintf(relay2_text, "\xE5\x8A\xA0\xE7\x83\xAD: \xE5\xBC\x80"); // ????: ??
        else sprintf(relay2_text, "\xE5\x8A\xA0\xE7\x83\xAD: \xE5\x85\xB3"); // ????: ??
        lv_label_set_text_static(lbl_relay2, relay2_text);
    }

    // Update Fan Status (?????????????)
    if(lbl_fan)
    {
        uint32_t arr_f2 = FAN_TIM->ARR; if(arr_f2 == 0) arr_f2 = 1000;
        // ???????PWM???????
        int pct = (int)(sys_fan_duty * 100 / (int)arr_f2);
        sprintf(fan_text, "\xE9\xA3\x8E\xE6\x89\x87: %d%%", pct); // ????: xx%
        lv_label_set_text_static(lbl_fan, fan_text);
    }

    // Update Light Status (???????????)
    if(lbl_light)
    {
        uint32_t arr_l = GTIM_TIMX_PWM->ARR; if(arr_l == 0) arr_l = 1000;
        // ??????PWM???????
        int pct2 = (int)(sys_light_duty * 100 / (int)arr_l);
        if(pct2 > 100) pct2 = 100;
        sprintf(light_text, "\xE7\x81\xAF\xE5\x85\x89: %d%%", pct2); // ???: xx%
        lv_label_set_text_static(lbl_light, light_text);
    }
}

static void on_close(lv_event_t *e)
{
    if(auto_task_timer) { lv_timer_del(auto_task_timer); auto_task_timer = NULL; }
    auto_scr = NULL;
}

void auto_app_open(lv_obj_t *parent)
{
    if(auto_scr) return;
    
    // Create Screen (???????????)
    auto_scr = lv_obj_create(NULL);
    lv_scr_load(auto_scr);
    lv_obj_add_event_cb(auto_scr, on_close, LV_EVENT_DELETE, NULL);
    lv_btn_back(auto_scr);
    auto_task_timer = lv_timer_create(auto_control_timer_cb, 1000, NULL);
    sys_auto_mode = 1;
    
    

    lv_obj_t *lbl_auto = lv_label_create(auto_scr);
    lv_label_set_text(lbl_auto, "Auto");
    lv_obj_set_style_text_font(lbl_auto, &myFont14, 0);
    lv_obj_align(lbl_auto, LV_ALIGN_TOP_LEFT, 36, 60);

    sw_auto_mode = create_switch(auto_scr, 1, 86, 50, sw_auto_event_cb);

    lv_obj_t *lbl_alarm = lv_label_create(auto_scr);
    lv_label_set_text(lbl_alarm, "Alarm");
    lv_obj_set_style_text_font(lbl_alarm, &myFont14, 0);
    lv_obj_align(lbl_alarm, LV_ALIGN_TOP_LEFT, 166, 60);

    sw_alarm_enable = create_switch(auto_scr, sys_alarm_mode ? 1 : 0, 216, 50, sw_alarm_event_cb);

    sb_temp_target  = create_spin_row_unit(auto_scr, "Temp", 0, 60, 2, temp_target, 116, 80 + 36);
    sb_humi_target  = create_spin_row_unit(auto_scr, "Humi", 0, 100, 3, humi_target, 116, 120 + 36);
    sb_ppm_max      = create_spin_row_unit(auto_scr, "PPM Max", 400, 5000, 4, ppm_high_alarm, 116, 160 + 36);
    sb_light_min    = create_spin_row_unit(auto_scr, "Light", 0, 100, 3, light_threshold, 116, 200 + 36);

    btn_apply = lv_btn_create(auto_scr);
    lv_obj_set_width(btn_apply, 64);
    lv_obj_align(btn_apply, LV_ALIGN_TOP_RIGHT, -2,2);
    lv_obj_add_event_cb(btn_apply, btn_apply_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *btn_lab = lv_label_create(btn_apply);
    lv_label_set_text(btn_lab, "Apply");
    lv_obj_set_style_text_font(btn_lab, &myFont14, 0);
    lv_obj_center(btn_lab);
}

// Auto Switch Callback (???????????)
static void sw_auto_event_cb(lv_event_t *e)
{
    sys_auto_mode = lv_obj_has_state(sw_auto_mode, LV_STATE_CHECKED) ? 1 : 0;
    if(sys_auto_mode) auto_control_step();
}

// Alarm Switch Callback (??????????)
static void sw_alarm_event_cb(lv_event_t *e)
{
    sys_alarm_mode = lv_obj_has_state(sw_alarm_enable, LV_STATE_CHECKED) ? 1 : 0;
}

static void btn_apply_event_cb(lv_event_t *e)
{
    int tset = lv_spinbox_get_value(sb_temp_target);
    int hset = lv_spinbox_get_value(sb_humi_target);
    int pmax = lv_spinbox_get_value(sb_ppm_max);
    int lthr = lv_spinbox_get_value(sb_light_min);

    if(tset < 0) tset = 0; if(tset > 60) tset = 60;
    if(hset < 0) hset = 0; if(hset > 100) hset = 100;
    if(pmax < 400) pmax = 400; if(pmax > 5000) pmax = 5000;
    if(lthr < 0) lthr = 0; if(lthr > 100) lthr = 100;

    temp_target = tset;
    humi_target = hset;
    ppm_high_alarm = pmax;
    light_threshold = lthr;
    auto_control_step();
}
static void sb_dec_event_cb(lv_event_t *e)
{
    lv_obj_t *sb = (lv_obj_t *)lv_event_get_user_data(e);
    lv_spinbox_decrement(sb);
}
static void sb_inc_event_cb(lv_event_t *e)
{
    lv_obj_t *sb = (lv_obj_t *)lv_event_get_user_data(e);
    lv_spinbox_increment(sb);
}
static lv_obj_t *create_switch(lv_obj_t *parent, int initial_checked, lv_coord_t x, lv_coord_t y, lv_event_cb_t cb)
{
    lv_obj_t *sw = lv_switch_create(parent);
    if(initial_checked) lv_obj_add_state(sw, LV_STATE_CHECKED); else lv_obj_clear_state(sw, LV_STATE_CHECKED);
    lv_obj_align(sw, LV_ALIGN_TOP_LEFT, x, y);
    lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, NULL);
    return sw;
}
static lv_obj_t *create_spin_row_nolabel(lv_obj_t * parent, int min, int max, int digits, int value, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * sb = lv_spinbox_create(parent);
    lv_obj_set_size(sb, 70, 32);
    lv_spinbox_set_range(sb, min, max);
    lv_spinbox_set_digit_format(sb, digits, 0);
    lv_spinbox_set_value(sb, value);
    lv_obj_set_style_text_font(sb, &myFont14, 0);
    lv_obj_align(sb, LV_ALIGN_TOP_LEFT, x, y);

    lv_obj_t * inc = lv_btn_create(parent);
    lv_obj_set_size(inc, 32, 32);
    lv_obj_align_to(inc, sb, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_add_event_cb(inc, sb_inc_event_cb, LV_EVENT_CLICKED, sb);
    lv_obj_t * inc_lbl = lv_label_create(inc);
    lv_label_set_text_static(inc_lbl, "+");
    lv_obj_set_style_text_font(inc_lbl, &myFont14, 0);
    lv_obj_center(inc_lbl);

    lv_obj_t * dec = lv_btn_create(parent);
    lv_obj_set_size(dec, 32, 32);
    lv_obj_align_to(dec, inc, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_add_event_cb(dec, sb_dec_event_cb, LV_EVENT_CLICKED, sb);
    lv_obj_t * dec_lbl = lv_label_create(dec);
    lv_label_set_text_static(dec_lbl, "-");
    lv_obj_set_style_text_font(dec_lbl, &myFont14, 0);
    lv_obj_center(dec_lbl);

    return sb;
}
static lv_obj_t *create_spin_row_unit(lv_obj_t * parent, const char *unit, int min, int max, int digits, int value, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * sb = lv_spinbox_create(parent);
    lv_obj_set_size(sb, 70, 32);
    lv_spinbox_set_range(sb, min, max);
    lv_spinbox_set_digit_format(sb, digits, 0);
    lv_spinbox_set_value(sb, value);
    lv_obj_set_style_text_font(sb, &myFont14, 0);
    lv_obj_align(sb, LV_ALIGN_TOP_LEFT, x, y);

    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text_static(lbl, unit);
    lv_obj_set_style_text_font(lbl, &myFont14, 0);
    lv_obj_align_to(lbl, sb, LV_ALIGN_OUT_LEFT_MID, -5, 0);

    lv_obj_t * inc = lv_btn_create(parent);
    lv_obj_set_size(inc, 32, 32);
    lv_obj_align_to(inc, sb, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_add_event_cb(inc, sb_inc_event_cb, LV_EVENT_CLICKED, sb);
    lv_obj_t * inc_lbl = lv_label_create(inc);
    lv_label_set_text_static(inc_lbl, "+");
    lv_obj_set_style_text_font(inc_lbl, &myFont14, 0);
    lv_obj_center(inc_lbl);

    lv_obj_t * dec = lv_btn_create(parent);
    lv_obj_set_size(dec, 32, 32);
    lv_obj_align_to(dec, inc, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_add_event_cb(dec, sb_dec_event_cb, LV_EVENT_CLICKED, sb);
    lv_obj_t * dec_lbl = lv_label_create(dec);
    lv_label_set_text_static(dec_lbl, "-");
    lv_obj_set_style_text_font(dec_lbl, &myFont14, 0);
    lv_obj_center(dec_lbl);

    return sb;
}
static lv_obj_t *add_spinbox_item(lv_obj_t *parent, const char *text, lv_obj_t **out, int min, int max, int init)
{
    lv_obj_t *lb = lv_label_create(parent);
    lv_obj_set_style_text_font(lb, &myFont14, 0);
    lv_label_set_text(lb, text);
    lv_obj_t *sb = lv_spinbox_create(parent);
    lv_spinbox_set_range(sb, min, max);
    lv_spinbox_set_value(sb, init);
    lv_obj_set_style_text_font(sb, &myFont14, 0);
    if(out) *out = sb;
    return sb;
}
static lv_obj_t *add_switch_item(lv_obj_t *parent, const char *text, lv_obj_t **out_sw, int initial_checked, lv_event_cb_t cb)
{
    lv_obj_t *grp = lv_obj_create(parent);
    lv_obj_set_size(grp, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(grp, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_gap(grp, 8, 0);
    make_minimal(grp);
    lv_obj_set_style_bg_opa(grp, LV_OPA_TRANSP, 0);
    lv_obj_t *l = lv_label_create(grp);
    lv_obj_set_style_text_font(l, &myFont14, 0);
    lv_label_set_text(l, text);
    lv_obj_t *sw = lv_switch_create(grp);
    if(initial_checked) lv_obj_add_state(sw, LV_STATE_CHECKED); else lv_obj_clear_state(sw, LV_STATE_CHECKED);
    lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, NULL);
    if(out_sw) *out_sw = sw;
    return grp;
}
static lv_obj_t *add_spinbox_row(lv_obj_t *parent, const char *label_text, lv_obj_t **out_sb, int min, int max, int init, int plus_first)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_gap(row, 8, 0);
    make_minimal(row);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);

    lv_obj_t *lb = lv_label_create(row);
    lv_obj_set_style_text_font(lb, &myFont14, 0);
    lv_label_set_text(lb, label_text);

    lv_obj_t *sb = lv_spinbox_create(row);
    lv_spinbox_set_range(sb, min, max);
    lv_spinbox_set_value(sb, init);
    lv_obj_set_style_text_font(sb, &myFont14, 0);

    lv_obj_t *btn_plus = lv_btn_create(row);
    lv_obj_set_size(btn_plus, 44, 32);
    lv_obj_add_event_cb(btn_plus, sb_inc_event_cb, LV_EVENT_CLICKED, sb);
    lv_obj_t *lbl_p = lv_label_create(btn_plus);
    lv_label_set_text(lbl_p, "+");
    lv_obj_set_style_text_font(lbl_p, &myFont14, 0);
    lv_obj_center(lbl_p);

    lv_obj_t *btn_minus = lv_btn_create(row);
    lv_obj_set_size(btn_minus, 44, 32);
    lv_obj_add_event_cb(btn_minus, sb_dec_event_cb, LV_EVENT_CLICKED, sb);
    lv_obj_t *lbl_m = lv_label_create(btn_minus);
    lv_label_set_text(lbl_m, "-");
    lv_obj_set_style_text_font(lbl_m, &myFont14, 0);
    lv_obj_center(lbl_m);

    if(!plus_first)
    {
        lv_obj_move_foreground(btn_minus);
        lv_obj_move_foreground(btn_plus);
    }

    if(out_sb) *out_sb = sb;
    return row;
}
/* declarations moved to top */
static void auto_control_timer_cb(lv_timer_t *t)
{
    (void)t;
    auto_control_step();
    if(sw_auto_mode){
        if(sys_auto_mode) lv_obj_add_state(sw_auto_mode, LV_STATE_CHECKED);
        else lv_obj_clear_state(sw_auto_mode, LV_STATE_CHECKED);
    }
}

static void auto_control_step(void)
{
    sys_control_step();
}

void stop_auto_control(void)
{
    sys_auto_mode = 0;
    RELAY1(0); sys_relay1_state = 0;
    RELAY2(0); sys_relay2_state = 0;
    FAN_TIM_CCRX = 0; sys_fan_duty = 0;
    LED1(0); sys_light_duty = 0;
    BEEP(0);
    if(sw_auto_mode) lv_obj_clear_state(sw_auto_mode, LV_STATE_CHECKED);
}
