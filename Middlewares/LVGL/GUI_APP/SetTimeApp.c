#include "LVGL/GUI_APP/lv_mainstart.h"
#include "lvgl.h"
#include "./BSP/RTC/rtc.h"
LV_FONT_DECLARE(myFont16)
LV_FONT_DECLARE(myFont14)
LV_FONT_DECLARE(lv_font_simsun_16_cjk)

// Set Time UI Variables (时间设置界面相关变量)
static lv_obj_t *time_scr; // 时间设置屏幕对象
static lv_obj_t *sb_year;  // 年份微调框
static lv_obj_t *sb_month; // 月份微调框
static lv_obj_t *sb_date;  // 日期微调框
static lv_obj_t *sb_hour;  // 小时微调框
static lv_obj_t *sb_min;   // 分钟微调框
static lv_obj_t *sb_sec;   // 秒钟微调框

// Increment Callback (增加按钮回调)
static void spinbox_inc_event(lv_event_t *e)
{
    lv_obj_t * sb = (lv_obj_t *)lv_event_get_user_data(e);
    lv_spinbox_increment(sb);
}

// Decrement Callback (减少按钮回调)
static void spinbox_dec_event(lv_event_t *e)
{
    lv_obj_t * sb = (lv_obj_t *)lv_event_get_user_data(e);
    lv_spinbox_decrement(sb);
}

// Save Time Callback (保存时间回调)
// 读取所有微调框的值并写入 RTC 硬件
static void time_save_event(lv_event_t *e)
{
    uint16_t y = (uint16_t)lv_spinbox_get_value(sb_year);
    uint8_t m = (uint8_t)lv_spinbox_get_value(sb_month);
    uint8_t d = (uint8_t)lv_spinbox_get_value(sb_date);
    uint8_t h = (uint8_t)lv_spinbox_get_value(sb_hour);
    uint8_t mi = (uint8_t)lv_spinbox_get_value(sb_min);
    uint8_t s = (uint8_t)lv_spinbox_get_value(sb_sec);
    
    rtc_set_time(y, m, d, h, mi, s); // 调用 RTC 驱动设置时间
    
    lv_scr_load(main_scr); // 返回主界面
    if(time_scr) lv_obj_del(time_scr);
    time_scr = NULL;
}


static void on_close(lv_event_t *e)
{
    time_scr = NULL;
}

// Helper: Create Spinbox Row (辅助函数: 创建一行微调框)
// 包含: 标签, 微调框, 加/减按钮
static lv_obj_t * create_spin_row(lv_obj_t * parent,
                                  const char * unit,
                                  int min,
                                  int max,
                                  int digits,
                                  int value,
                                  lv_coord_t x,
                                  lv_coord_t y,
                                  lv_style_t * spin_style,
                                  lv_style_t * btn_style)
{
    // Create Spinbox (创建微调框)
    lv_obj_t * sb = lv_spinbox_create(parent);
    lv_obj_set_size(sb, 70, 32);
    lv_spinbox_set_range(sb, min, max);
    lv_spinbox_set_digit_format(sb, digits, 0);
    lv_spinbox_set_value(sb, value);
    lv_obj_align(sb, LV_ALIGN_LEFT_MID, x, y);
    lv_obj_add_style(sb, spin_style, LV_PART_MAIN);

    // Create Unit Label (创建单位标签)
    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text_static(lbl, unit);
    lv_obj_set_style_text_font(lbl, &myFont14, 0);
    lv_obj_align_to(lbl, sb, LV_ALIGN_OUT_LEFT_MID, -5, 0);

    // Create Increment Button (创建增加按钮)
    lv_obj_t * inc = lv_btn_create(parent);
    lv_obj_set_size(inc, 32, 32);
    lv_obj_align_to(inc, sb, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_add_event_cb(inc, spinbox_inc_event, LV_EVENT_CLICKED, sb);
    lv_obj_add_style(inc, btn_style, LV_PART_MAIN);
    lv_obj_add_style(inc, btn_style, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_t * inc_lbl = lv_label_create(inc);
    lv_label_set_text_static(inc_lbl, "+");
    lv_obj_center(inc_lbl);

    // Create Decrement Button (创建减少按钮)
    lv_obj_t * dec = lv_btn_create(parent);
    lv_obj_set_size(dec, 32, 32);
    lv_obj_align_to(dec, inc, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_add_event_cb(dec, spinbox_dec_event, LV_EVENT_CLICKED, sb);
    lv_obj_add_style(dec, btn_style, LV_PART_MAIN);
    lv_obj_add_style(dec, btn_style, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_t * dec_lbl = lv_label_create(dec);
    lv_label_set_text_static(dec_lbl, "-");
    lv_obj_center(dec_lbl);

    return sb;
}

void settime_app_open(lv_obj_t *parent)
{
    if(time_scr) return;
    rtc_get_time(); // 获取当前 RTC 时间
    
    // Create Screen (创建屏幕)
    time_scr = lv_obj_create(NULL);
    lv_scr_load(time_scr);
    lv_obj_add_event_cb(time_scr, on_close, LV_EVENT_DELETE, NULL);
    lv_btn_back(time_scr);
    
    // Setup Styles (设置极简样式)
    static lv_style_t style_btn_plain;
    static lv_style_t style_spin_plain;
    lv_style_init(&style_btn_plain);
    lv_style_set_bg_grad_dir(&style_btn_plain, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_btn_plain, 0);
    lv_style_set_anim_time(&style_btn_plain, 0);

    lv_style_init(&style_spin_plain);
    lv_style_set_bg_grad_dir(&style_spin_plain, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_spin_plain, 0);
    lv_style_set_anim_time(&style_spin_plain, 0);

    // Title (标题)
    lv_obj_t *title = lv_label_create(time_scr);
    lv_label_set_text(title, "\xE8\xAE\xBE\xE7\xBD\xAE\xE6\x97\xB6\xE9\x97\xB4"); // 设置时间
    lv_obj_set_style_text_font(title, &myFont16, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    // Create Rows for Y/M/D H:M:S (创建年月日时分秒行)
    sb_year = create_spin_row(time_scr, "\xE5\xB9\xB4", 1970, 2105, 4, calendar.year, 30, -30, &style_spin_plain, &style_btn_plain); // 年

    sb_month = create_spin_row(time_scr, "\xE6\x9C\x88", 1, 12, 2, calendar.month, 30, 10, &style_spin_plain, &style_btn_plain); // 月

    sb_date = create_spin_row(time_scr, "\xE6\x97\xA5", 1, 31, 2, calendar.date, 30, 50, &style_spin_plain, &style_btn_plain); // 日

    sb_hour = create_spin_row(time_scr, "\xE6\x97\xB6", 0, 23, 2, calendar.hour, 30, 90, &style_spin_plain, &style_btn_plain); // 时

    sb_min = create_spin_row(time_scr, "\xE5\x88\x86", 0, 59, 2, calendar.min, 30, 130, &style_spin_plain, &style_btn_plain); // 分

    sb_sec = create_spin_row(time_scr, "\xE7\xA7\x92", 0, 59, 2, calendar.sec, 30, 170, &style_spin_plain, &style_btn_plain); // 秒

    // Save Button (保存按钮)
    lv_obj_t * save = lv_btn_create(time_scr);
    lv_obj_set_size(save, 100, 36);
    lv_obj_align(save, LV_ALIGN_TOP_RIGHT, -2,2);
    lv_obj_add_event_cb(save, time_save_event, LV_EVENT_CLICKED, NULL);
    lv_obj_add_style(save, &style_btn_plain, LV_PART_MAIN);
    lv_obj_add_style(save, &style_btn_plain, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_anim_time(save, 0, LV_PART_MAIN);
    lv_obj_set_style_anim_time(save, 0, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_t * s_lbl = lv_label_create(save);
    lv_label_set_text_static(s_lbl, "\xE4\xBF\x9D\xE5\xAD\x98"); // 保存
    lv_obj_set_style_text_font(s_lbl, &myFont14, 0);
    lv_obj_center(s_lbl);
}

