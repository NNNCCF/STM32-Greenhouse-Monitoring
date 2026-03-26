#include "LVGL/GUI_APP/lv_mainstart.h"
#include "lvgl.h"
#include "./BSP/LED/led.h"
#include "./BSP/BEEP/beep.h"
#include "./BSP/RELAY/relay.h"
#include "./BSP/TIMER/gtim.h"
#include "./BSP/UserPWM/UserPWM.h"
LV_FONT_DECLARE(myFont14)
LV_FONT_DECLARE(myFont16)

// Manual Mode Variables (???????????????)
static lv_obj_t *state_scr;        // ????????????
static lv_obj_t *l_dht;            // DHT11 ???????
static lv_obj_t *l_ds;             // DS18B20 ?????
static lv_obj_t *l_mq;             // MQ135 ??????
static lv_obj_t *l_ls;             // 光敏传感器标签
static lv_timer_t *state_timer;    // ???????????
static lv_obj_t *relay1_sw;        // ?????1????
static lv_obj_t *relay2_sw;        // ?????2????
static lv_obj_t *relay3_sw;        // ?????3????
static lv_obj_t *relay1_lbl;       // ?????1?????
static lv_obj_t *relay2_lbl;       // ?????2?????
static lv_obj_t *relay3_lbl;       // ?????3?????
static lv_obj_t *fan_slider;       // ???????
static lv_obj_t *fan_duty_lbl;     // ??????????
static lv_obj_t *light_slider;     // ???????
static lv_obj_t *light_duty_lbl;   // ?????????
volatile int debug_beep_status = 0; // ????????????
static int fan_percent_mem = 50;   // ??????????
static int light_percent_mem = 50; // ?????????


// Relay 1 Event Callback (?????1??????)
static void relay1_event(lv_event_t *e)
{
    lv_obj_t * sw = lv_event_get_target(e);
    int on = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1 : 0;
    RELAY1(on); // ???????
    sys_relay1_state = on; // ?????????
    if(relay1_lbl) lv_label_set_text_static(relay1_lbl, on ? "\xE5\xBC\x80" : "\xE5\x85\xB3"); // ??/??
}

// Relay 2 Event Callback (?????2??????)
static void relay2_event(lv_event_t *e)
{
    lv_obj_t * sw = lv_event_get_target(e);
    int on = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1 : 0;
    RELAY2(on); // ???????
    sys_relay2_state = on; // ?????????
    if(relay2_lbl) lv_label_set_text_static(relay2_lbl, on ? "\xE5\xBC\x80" : "\xE5\x85\xB3"); // ??/??
}

// Relay 3 Event Callback (?????3/????????????)
static void relay3_event(lv_event_t *e)
{
    lv_obj_t * sw = lv_event_get_target(e);
    int on = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1 : 0;
    debug_beep_status = on; 
    BEEP(on); // ??????????
    // ???? PB8 ??????
    if(on) HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
    else HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);

    if(relay3_lbl) lv_label_set_text_static(relay3_lbl, on ? "\xE5\xBC\x80" : "\xE5\x85\xB3"); // ??/??
}

// Fan Slider Callback (?????????)
static void fan_slider_event(lv_event_t *e)
{
    lv_obj_t * sl = lv_event_get_target(e);
    int val = (int)lv_slider_get_value(sl);
    int duty = (val * 999) / 100; // ??? 0-999
    FAN_TIM_CCRX = (uint16_t)duty; // ????PWM CCR?????
    sys_fan_duty = duty;
    fan_percent_mem = val;
    char buf[16];
    sprintf(buf, "%d%%", val);
    if(fan_duty_lbl) lv_label_set_text(fan_duty_lbl, buf);
}

// Light Slider Callback (???????)
static void light_slider_event(lv_event_t *e)
{
    lv_obj_t * sl = lv_event_get_target(e);
    int val = (int)lv_slider_get_value(sl);
    int duty = (val * 999) / 100; // ??? 0-999
    GTIM_TIMX_PWM_CHY_CCRX = duty; // ????PWM CCR?????
    sys_light_duty = duty;
    light_percent_mem = val;
    char buf[16];
    sprintf(buf, "%d%%", val);
    if(light_duty_lbl) lv_label_set_text(light_duty_lbl, buf);
}


// State Update Task (??????????)
// ????????? (1Hz), ??????????????????????
static void state_update(lv_timer_t *t)
{
    // Sync Relays (??????????)
    // ???????????????????????????????????UI????
    if(relay1_sw) {
        int current = lv_obj_has_state(relay1_sw, LV_STATE_CHECKED) ? 1 : 0;
        if(current != sys_relay1_state) {
            if(sys_relay1_state) lv_obj_add_state(relay1_sw, LV_STATE_CHECKED);
            else lv_obj_clear_state(relay1_sw, LV_STATE_CHECKED);
            if(relay1_lbl) lv_label_set_text_static(relay1_lbl, sys_relay1_state ? "\xE5\xBC\x80" : "\xE5\x85\xB3"); // ??/??
        }
    }
    if(relay2_sw) {
        int current = lv_obj_has_state(relay2_sw, LV_STATE_CHECKED) ? 1 : 0;
        if(current != sys_relay2_state) {
            if(sys_relay2_state) lv_obj_add_state(relay2_sw, LV_STATE_CHECKED);
            else lv_obj_clear_state(relay2_sw, LV_STATE_CHECKED);
            if(relay2_lbl) lv_label_set_text_static(relay2_lbl, sys_relay2_state ? "\xE5\xBC\x80" : "\xE5\x85\xB3"); // ??/??
        }
    }
    if(relay3_sw) {
        int current = lv_obj_has_state(relay3_sw, LV_STATE_CHECKED) ? 1 : 0;
        if(current != debug_beep_status) {
            if(debug_beep_status) lv_obj_add_state(relay3_sw, LV_STATE_CHECKED);
            else lv_obj_clear_state(relay3_sw, LV_STATE_CHECKED);
            if(relay3_lbl) lv_label_set_text_static(relay3_lbl, debug_beep_status ? "\xE5\xBC\x80" : "\xE5\x85\xB3"); // ??/??
        }
    }
    
    // Sync Fan Slider (??????????)
    // ???????????????????????????????????????????
    if(fan_slider && !lv_obj_has_state(fan_slider, LV_STATE_PRESSED)) {
        int target_val = (sys_fan_duty * 100) / 999;
        if(target_val > 100) target_val = 100;
        if((int)lv_slider_get_value(fan_slider) != target_val) {
            lv_slider_set_value(fan_slider, target_val, LV_ANIM_OFF);
            char buf[16];
            sprintf(buf, "%d%%", target_val);
            if(fan_duty_lbl) lv_label_set_text(fan_duty_lbl, buf);
            fan_percent_mem = target_val;
        }
    }

    // Sync Light Slider (????????)
    if(light_slider && !lv_obj_has_state(light_slider, LV_STATE_PRESSED)) {
        int target_val = (sys_light_duty * 100) / 999;
        if(target_val > 100) target_val = 100;
        if((int)lv_slider_get_value(light_slider) != target_val) {
            lv_slider_set_value(light_slider, target_val, LV_ANIM_OFF);
            char buf[16];
            sprintf(buf, "%d%%", target_val);
            if(light_duty_lbl) lv_label_set_text(light_duty_lbl, buf);
            light_percent_mem = target_val;
        }
    }

    // Update Sensor Data (????????????????)
    if(l_dht)
    {
        if(dht_valid_cache)
        {
            char buf[64];
            // ???:xx??C ???:xx%
            sprintf(buf,"\xE6\xB8\xA9\xE5\xBA\xA6:%d\xC2\xB0C \xE6\xB9\xBF\xE5\xBA\xA6:%d%%", dht_temp_cache, dht_hum_cache);
            lv_label_set_text(l_dht, buf);
        }
        else
        {
            lv_label_set_text(l_dht, "--\xC2\xB0C --%");
        }
    }
    if(l_ds)
    {
        if(ds_valid_cache)
        {
            float tval = ds_temp10_cache / 10.0f;
            char sbuf[72];
            sprintf(sbuf,"%.1f\xC2\xB0C", tval);
            lv_label_set_text(l_ds, sbuf);
        }
        else
        {
            lv_label_set_text(l_ds, "--.-\xC2\xB0C");
        }
    }
    if(l_mq)
    {
        if(mq_valid_cache)
        {
            char mbuf[32];
            sprintf(mbuf,"%uppm", (unsigned)mq_ppm_cache);
            lv_label_set_text(l_mq, mbuf);
        }
        else
        {
            lv_label_set_text(l_mq, "-- ppm");
        }
    }
    if(l_ls)
    {
        char lbuf[24];
        if(lsens_valid_cache)
        {
            sprintf(lbuf, "%u%%", (unsigned)lsens_val_cache);
            lv_label_set_text(l_ls, lbuf);
        }
        else
        {
            lv_label_set_text(l_ls, "-- %");
        }
    }
}

static void on_close(lv_event_t *e)
{
    if(state_timer) { lv_timer_del(state_timer); state_timer = NULL; }
    state_scr = NULL;
    relay1_sw = NULL;
    relay2_sw = NULL;
    relay3_sw = NULL;
    relay1_lbl = NULL;
    relay2_lbl = NULL;
    relay3_lbl = NULL;
    fan_slider = NULL;
    fan_duty_lbl = NULL;
    light_slider = NULL;
    light_duty_lbl = NULL;
}

void state_app_open(lv_obj_t *parent)
{
    if(state_scr) return;
    
    fan_percent_mem = (sys_fan_duty * 100) / 999;
    light_percent_mem = (sys_light_duty * 100) / 999;
    state_scr = lv_obj_create(NULL);
    lv_scr_load(state_scr);
    lv_obj_set_scroll_dir(state_scr, LV_DIR_VER);
    lv_obj_add_event_cb(state_scr, on_close, LV_EVENT_DELETE, NULL);
    lv_btn_back(state_scr);
    lv_obj_set_style_pad_all(state_scr, 0, 0);
    lv_obj_set_style_pad_gap(state_scr, 0, 0);
    lv_obj_set_flex_flow(state_scr, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(state_scr, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    lv_obj_t * sensor_cont = lv_obj_create(state_scr);
    lv_obj_clear_flag(sensor_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(sensor_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(sensor_cont, 0, 0);
    lv_obj_set_style_pad_all(sensor_cont, 0, 0);
    lv_obj_set_style_pad_gap(sensor_cont, 0, 0);
    lv_obj_set_flex_flow(sensor_cont, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_width(sensor_cont, 480);

    lv_obj_t * dht_row = lv_obj_create(sensor_cont);
    lv_obj_clear_flag(dht_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(dht_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(dht_row, 0, 0);
    lv_obj_set_style_pad_all(dht_row, 0, 0);
    lv_obj_set_width(dht_row, lv_pct(100));
    lv_obj_set_height(dht_row, 45);
    lv_obj_set_flex_flow(dht_row, LV_FLEX_FLOW_ROW);
    lv_obj_t * dht_name = lv_label_create(dht_row);
    lv_obj_set_style_text_font(dht_name, &myFont14, 0);
    lv_label_set_text(dht_name, "DHT11:");
    lv_obj_set_width(dht_name, 96);
    lv_obj_align(dht_name, LV_ALIGN_LEFT_MID, 0, 0);
    l_dht = lv_label_create(dht_row);
    lv_obj_set_style_text_font(l_dht, &myFont14, 0);
    lv_obj_set_width(l_dht, 240);
    lv_label_set_long_mode(l_dht, LV_LABEL_LONG_CLIP);
    lv_obj_align(l_dht, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t * dht_sp = lv_label_create(dht_row);
    lv_obj_set_width(dht_sp, 64);
    lv_label_set_text(dht_sp, "");

    lv_obj_t * ds_row = lv_obj_create(sensor_cont);
    lv_obj_clear_flag(ds_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(ds_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ds_row, 0, 0);
    lv_obj_set_style_pad_all(ds_row, 0, 0);
    lv_obj_set_width(ds_row, lv_pct(100));
    lv_obj_set_height(ds_row, 45);
    lv_obj_set_flex_flow(ds_row, LV_FLEX_FLOW_ROW);
    lv_obj_t * ds_name = lv_label_create(ds_row);
    lv_obj_set_style_text_font(ds_name, &myFont14, 0);
    lv_label_set_text(ds_name, "DS18B20:");
    lv_obj_set_width(ds_name, 96);
    lv_obj_align(ds_name, LV_ALIGN_LEFT_MID, 0, 0);
    l_ds = lv_label_create(ds_row);
    lv_obj_set_style_text_font(l_ds, &myFont14, 0);
    lv_obj_set_width(l_ds, 240);
    lv_label_set_long_mode(l_ds, LV_LABEL_LONG_CLIP);
    lv_obj_align(l_ds, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t * ds_sp = lv_label_create(ds_row);
    lv_obj_set_width(ds_sp, 64);
    lv_label_set_text(ds_sp, "");

    lv_obj_t * mq_row = lv_obj_create(sensor_cont);
    lv_obj_clear_flag(mq_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(mq_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(mq_row, 0, 0);
    lv_obj_set_style_pad_all(mq_row, 0, 0);
    lv_obj_set_width(mq_row, lv_pct(100));
    lv_obj_set_height(mq_row, 45);
    lv_obj_set_flex_flow(mq_row, LV_FLEX_FLOW_ROW);
    lv_obj_t * mq_name = lv_label_create(mq_row);
    lv_obj_set_style_text_font(mq_name, &myFont14, 0);
    lv_label_set_text(mq_name, "MQ135:");
    lv_obj_set_width(mq_name, 96);
    lv_obj_align(mq_name, LV_ALIGN_LEFT_MID, 0, 0);
    l_mq = lv_label_create(mq_row);
    lv_obj_set_style_text_font(l_mq, &myFont14, 0);
    lv_obj_set_width(l_mq, 240);
    lv_label_set_long_mode(l_mq, LV_LABEL_LONG_CLIP);
    lv_obj_align(l_mq, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t * mq_sp = lv_label_create(mq_row);
    lv_obj_set_width(mq_sp, 64);
    lv_label_set_text(mq_sp, "");

    lv_obj_t * ls_row = lv_obj_create(sensor_cont);
    lv_obj_clear_flag(ls_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(ls_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ls_row, 0, 0);
    lv_obj_set_style_pad_all(ls_row, 0, 0);
    lv_obj_set_width(ls_row, lv_pct(100));
    lv_obj_set_height(ls_row, 45);
    lv_obj_set_flex_flow(ls_row, LV_FLEX_FLOW_ROW);
    lv_obj_t * ls_name = lv_label_create(ls_row);
    lv_obj_set_style_text_font(ls_name, &myFont14, 0);
    lv_label_set_text(ls_name, "\xE5\x85\x89\xE6\x95\x8F:");
    lv_obj_set_width(ls_name, 96);
    lv_obj_align(ls_name, LV_ALIGN_LEFT_MID, 0, 0);
    l_ls = lv_label_create(ls_row);
    lv_obj_set_style_text_font(l_ls, &myFont14, 0);
    lv_obj_set_width(l_ls, 240);
    lv_label_set_long_mode(l_ls, LV_LABEL_LONG_CLIP);
    lv_obj_align(l_ls, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t * ls_sp = lv_label_create(ls_row);
    lv_obj_set_width(ls_sp, 64);
    lv_label_set_text(ls_sp, "");

    lv_obj_t * r1_cont = lv_obj_create(state_scr);
    lv_obj_clear_flag(r1_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(r1_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(r1_cont, 0, 0);
    lv_obj_set_style_pad_all(r1_cont, 0, 0);
    lv_obj_set_style_pad_gap(r1_cont, 0, 0);
    lv_obj_set_flex_flow(r1_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_width(r1_cont, 480);
    lv_obj_set_height(r1_cont, 45);
    lv_obj_t * r1_title = lv_label_create(r1_cont);
    lv_obj_set_style_text_font(r1_title, &myFont14, 0);
    lv_label_set_text(r1_title, "\xE7\xBB\xA7\xE7\x94\xB5\xE5\x99\xA8 1:");
    lv_obj_set_width(r1_title, 96);
    lv_obj_align(r1_title, LV_ALIGN_LEFT_MID, 0, 0);
    relay1_sw = lv_switch_create(r1_cont);
    lv_obj_add_event_cb(relay1_sw, relay1_event, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_set_style_bg_grad_dir(relay1_sw, LV_GRAD_DIR_NONE, LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(relay1_sw, LV_GRAD_DIR_NONE, LV_PART_KNOB);
    lv_obj_set_width(relay1_sw, 88);
    lv_obj_align(relay1_sw, LV_ALIGN_LEFT_MID, 0, 0);
    if(sys_relay1_state) lv_obj_add_state(relay1_sw, LV_STATE_CHECKED);

    lv_obj_t * r1_pad = lv_label_create(r1_cont);
    lv_obj_set_width(r1_pad, 36);
    lv_label_set_text(r1_pad, "");
    relay1_lbl = lv_label_create(r1_cont);
    lv_obj_set_style_text_font(relay1_lbl, &myFont14, 0);
    lv_label_set_text_static(relay1_lbl, sys_relay1_state ? "\xE5\xBC\x80" : "\xE5\x85\xB3");
    lv_obj_set_width(relay1_lbl, 64);

    lv_obj_t * r2_cont = lv_obj_create(state_scr);
    lv_obj_clear_flag(r2_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(r2_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(r2_cont, 0, 0);
    lv_obj_set_style_pad_all(r2_cont, 0, 0);
    lv_obj_set_style_pad_gap(r2_cont, 0, 0);
    lv_obj_set_flex_flow(r2_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_width(r2_cont, 480);
    lv_obj_set_height(r2_cont, 45);
    lv_obj_t * r2_title = lv_label_create(r2_cont);
    lv_obj_set_style_text_font(r2_title, &myFont14, 0);
    lv_label_set_text(r2_title, "\xE7\xBB\xA7\xE7\x94\xB5\xE5\x99\xA8 2:");
    lv_obj_set_width(r2_title, 96);
    lv_obj_align(r2_title, LV_ALIGN_LEFT_MID, 0, 0);
    relay2_sw = lv_switch_create(r2_cont);
    lv_obj_add_event_cb(relay2_sw, relay2_event, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_set_style_bg_grad_dir(relay2_sw, LV_GRAD_DIR_NONE, LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(relay2_sw, LV_GRAD_DIR_NONE, LV_PART_KNOB);
    lv_obj_set_width(relay2_sw, 88);
    lv_obj_align(relay2_sw, LV_ALIGN_LEFT_MID, 0, 0);
    if(sys_relay2_state) lv_obj_add_state(relay2_sw, LV_STATE_CHECKED);

    lv_obj_t * r2_pad = lv_label_create(r2_cont);
    lv_obj_set_width(r2_pad, 36);
    lv_label_set_text(r2_pad, "");
    relay2_lbl = lv_label_create(r2_cont);
    lv_obj_set_style_text_font(relay2_lbl, &myFont14, 0);
    lv_label_set_text_static(relay2_lbl, sys_relay2_state ? "\xE5\xBC\x80" : "\xE5\x85\xB3");
    lv_obj_set_width(relay2_lbl, 64);

    lv_obj_t * r3_cont = lv_obj_create(state_scr);
    lv_obj_clear_flag(r3_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(r3_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(r3_cont, 0, 0);
    lv_obj_set_style_pad_all(r3_cont, 0, 0);
    lv_obj_set_style_pad_gap(r3_cont, 0, 0);
    lv_obj_set_flex_flow(r3_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_width(r3_cont, 480);
    lv_obj_set_height(r3_cont, 45);
    lv_obj_t * r3_title = lv_label_create(r3_cont);
    lv_obj_set_style_text_font(r3_title, &myFont14, 0);
    lv_label_set_text(r3_title, "\xE7\xBB\xA7\xE7\x94\xB5\xE5\x99\xA8 3:");
    lv_obj_set_width(r3_title, 96);
    lv_obj_align(r3_title, LV_ALIGN_LEFT_MID, 0, 0);
    relay3_sw = lv_switch_create(r3_cont);
    lv_obj_add_event_cb(relay3_sw, relay3_event, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_set_style_bg_grad_dir(relay3_sw, LV_GRAD_DIR_NONE, LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(relay3_sw, LV_GRAD_DIR_NONE, LV_PART_KNOB);
    lv_obj_set_width(relay3_sw, 88);
    lv_obj_align(relay3_sw, LV_ALIGN_LEFT_MID, 0, 0);
    if(debug_beep_status) lv_obj_add_state(relay3_sw, LV_STATE_CHECKED);

    lv_obj_t * r3_pad = lv_label_create(r3_cont);
    lv_obj_set_width(r3_pad, 36);
    lv_label_set_text(r3_pad, "");
    relay3_lbl = lv_label_create(r3_cont);
    lv_obj_set_style_text_font(relay3_lbl, &myFont14, 0);
    lv_label_set_text_static(relay3_lbl, debug_beep_status ? "\xE5\xBC\x80" : "\xE5\x85\xB3");
    lv_obj_set_width(relay3_lbl, 64);

    lv_obj_t * fan_cont = lv_obj_create(state_scr);
    lv_obj_clear_flag(fan_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(fan_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(fan_cont, 0, 0);
    lv_obj_set_style_pad_all(fan_cont, 0, 0);
    lv_obj_set_style_pad_gap(fan_cont, 0, 0);
    lv_obj_set_flex_flow(fan_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_width(fan_cont, 480);
    lv_obj_set_height(fan_cont, 45);
    lv_obj_t * fan_title = lv_label_create(fan_cont);
    lv_obj_set_style_text_font(fan_title, &myFont14, 0);
    lv_label_set_text(fan_title, "\xE9\xA3\x8E\xE6\x89\x87\xE8\xB0\x83\xE9\x80\x9F:");
    lv_obj_set_width(fan_title, 96);
    lv_obj_align(fan_title, LV_ALIGN_LEFT_MID, 0, 0);
    fan_slider = lv_slider_create(fan_cont);
    lv_obj_set_width(fan_slider, 160);
    lv_obj_set_height(fan_slider, 20);
    lv_obj_align(fan_slider, LV_ALIGN_LEFT_MID, 0, 0);
    lv_slider_set_range(fan_slider, 0, 100);
    lv_slider_set_value(fan_slider, fan_percent_mem, LV_ANIM_OFF);
    lv_obj_add_event_cb(fan_slider, fan_slider_event, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_t * fan_pad = lv_label_create(fan_cont);
    lv_obj_set_width(fan_pad, 20);
    lv_label_set_text(fan_pad, "");
    fan_duty_lbl = lv_label_create(fan_cont);
    lv_obj_set_style_text_font(fan_duty_lbl, &myFont14, 0);
    {
        int val = fan_percent_mem;
        char buf[16]; sprintf(buf, "%d%%", val);
        if(fan_duty_lbl) lv_label_set_text(fan_duty_lbl, buf);
    }
    lv_obj_set_width(fan_duty_lbl, 64);

    lv_obj_t * light_cont = lv_obj_create(state_scr);
    lv_obj_clear_flag(light_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(light_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(light_cont, 0, 0);
    lv_obj_set_style_pad_all(light_cont, 0, 0);
    lv_obj_set_style_pad_gap(light_cont, 0, 0);
    lv_obj_set_flex_flow(light_cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_width(light_cont, 480);
    lv_obj_set_height(light_cont, 45);
    lv_obj_t * light_title = lv_label_create(light_cont);
    lv_obj_set_style_text_font(light_title, &myFont14, 0);
    lv_label_set_text(light_title, "\xE7\x81\xAF\xE5\x85\x89\xE4\xBA\xAE\xE5\xBA\xA6:");
    lv_obj_set_width(light_title, 96);
    lv_obj_align(light_title, LV_ALIGN_LEFT_MID, 0, 0);
    light_slider = lv_slider_create(light_cont);
    lv_obj_set_width(light_slider, 160);
    lv_obj_set_height(light_slider, 20);
    lv_obj_align(light_slider, LV_ALIGN_LEFT_MID, 0, 0);
    lv_slider_set_range(light_slider, 0, 100);
    lv_slider_set_value(light_slider, light_percent_mem, LV_ANIM_OFF);
    lv_obj_add_event_cb(light_slider, light_slider_event, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_t * light_pad = lv_label_create(light_cont);
    lv_obj_set_width(light_pad, 20);
    lv_label_set_text(light_pad, "");
    light_duty_lbl = lv_label_create(light_cont);
    lv_obj_set_style_text_font(light_duty_lbl, &myFont14, 0);
    {
        int val = light_percent_mem;
        char buf[16]; sprintf(buf, "%d%%", val);
        if(light_duty_lbl) lv_label_set_text(light_duty_lbl, buf);
    }
    lv_obj_set_width(light_duty_lbl, 64);

    state_update(NULL);
    state_timer = lv_timer_create(state_update, 1000, NULL);
}
