#include "launcher/wifi_setup.h"
#include "launcher/app_registry.h"
#include "apps/home/home_upload.h"
#include "apps/home/home_profile.h"
#include "wifi_manager.h"
#include "ssid_manager.h"
#include "bsp_display.h"
#include "bsp_battery.h"
#include "ui_pixel.h"
#include "app_fonts.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <atomic>
#include "app_locale.h"

namespace {
std::atomic<bool> s_required{false};
std::atomic<bool> s_active{false};
std::atomic<bool> s_completing{false};
// Stay lit while the user is likely at the phone; after that the normal screen
// timeout applies, so a device left on this page does not drain its battery.
constexpr int64_t kSetupAwakeUs = 5 * 60 * 1000000LL;
std::atomic<int64_t> s_started_us{0};
lv_obj_t *s_screen = nullptr;
lv_obj_t *s_status = nullptr;
ui_pixel_battery_t s_battery{};
uint32_t s_battery_tick;

lv_obj_t *line(const char *text, int y, uint32_t color, const lv_font_t *font = &buddy_font_16) {
    auto *label = ui_pixel_label(s_screen, text, font, color);
    lv_obj_set_pos(label, 12, y);
    lv_obj_set_width(label, 216);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    return label;
}
}

void wifi_setup_require_initial(void) { s_required = true; }
bool wifi_setup_can_leave(void) { return !home_upload_busy(); }
void wifi_setup_init(void) {}

void wifi_setup_start(void) {
    s_started_us = esp_timer_get_time();
    s_active = true;
    home_profile_init();
    if (SsidManager::GetInstance().GetSsidList().empty()) s_required = true;
    auto &wifi = WifiManager::GetInstance();
    wifi.StartConfigAp(true); // DNS/AP only; one shared HTTP server owns the full flow.
    const auto err = home_upload_start();
    bsp_lvgl_lock(-1);
    s_screen = lv_obj_create(nullptr);
    lv_obj_remove_flag(s_screen, LV_OBJ_FLAG_SCROLLABLE);
    ui_pixel_background(s_screen);
    auto *top=ui_pixel_top_bar(s_screen);
    auto *name=ui_pixel_label(top,PASSPORT_TR("Phone Setup", "Phone Setup"),&buddy_font_16,UI_TEXT);lv_obj_align(name,LV_ALIGN_LEFT_MID,12,0);
    s_battery=ui_pixel_battery_create(top,UI_STATUS_BATTERY_X,6,UI_TEXT,&lv_font_montserrat_14);
    ui_pixel_battery_set(&s_battery,bsp_battery_soc());s_battery_tick=lv_tick_get();
    const bool from_settings = app_registry_setup_back_target() == APP_ID_SETTINGS;
    auto *welcome = line(s_required && !from_settings ? PASSPORT_TR("Welcome to Passport OS", "Welcome to Passport OS") : PASSPORT_TR("Setup via Phone", "Setup via Phone"),44,UI_TEXT,&ui_font_20);
    // The complete product name needs slightly more than the usual 216px row.
    lv_obj_set_pos(welcome, 8, 44);
    lv_obj_set_width(welcome, 224);
    line(PASSPORT_TR("1 Join device hotspot", "1 Join device hotspot"),84,UI_TEXT_DIM);
    auto *ssid = line(wifi.GetApSsid().c_str(),110,UI_ACCENT,&ui_font_20);
    lv_obj_set_pos(ssid, 8, 110);
    lv_obj_set_width(ssid, 224);
    line(PASSPORT_TR("2 Open in browser", "2 Open in browser"),158,UI_TEXT_DIM);
    line("192.168.4.1",190,UI_ACCENT,&ui_digits_32);
    s_status=line(err==ESP_OK?PASSPORT_TR("Keep Wi-Fi if no internet", "Keep Wi-Fi if no internet"):PASSPORT_TR("Failed - OK to retry", "Failed - OK to retry"),242,UI_TEXT_DIM);
    lv_obj_set_height(s_status,22);lv_label_set_long_mode(s_status,LV_LABEL_LONG_DOT);
    const char *back_hint = from_settings ? PASSPORT_TR("Hold OK: Settings", "Hold OK: Settings") :
                            s_required ? PASSPORT_TR("Hold OK: Skip", "Hold OK: Skip") : PASSPORT_TR("Hold OK: Home", "Hold OK: Home");
    ui_pixel_footer(s_screen,PASSPORT_TR("Wi-Fi, profile & card", "Wi-Fi, profile & card"),back_hint,&buddy_font_16);
    lv_screen_load(s_screen);
    bsp_lvgl_unlock();
    app_registry_keep_awake();
}

void wifi_setup_stop(void) {
    s_active = false;
    home_upload_stop();
    WifiManager::GetInstance().StopConfigAp();
    if (!SsidManager::GetInstance().GetSsidList().empty()) WifiManager::GetInstance().StartStation();
    bsp_lvgl_lock(-1);
    if (s_screen) lv_obj_delete(s_screen);
    s_screen = s_status = nullptr;
    bsp_lvgl_unlock();
}

void wifi_setup_on_key(uint8_t btn, app_btn_event_t event, uint16_t) {
    if (btn == BSP_BTN_OK && event == BTN_EVT_CLICK && !home_upload_active()) {
        const auto err = home_upload_start();
        bsp_lvgl_lock(-1);
        ui_pixel_label_set_text(s_status, err == ESP_OK ? PASSPORT_TR("Refresh phone browser", "Refresh phone browser") : PASSPORT_TR("Start failed. Reboot", "Start failed. Reboot"));
        bsp_lvgl_unlock();
    }
}

void wifi_setup_tick(void) {
    if (!s_active.load()) return;
    if (home_upload_busy() || esp_timer_get_time() - s_started_us.load() < kSetupAwakeUs)
        app_registry_keep_awake();
    if (home_upload_finished()) {
        // Home's JPEG decoder needs >4 KB stack; never switch from sys_mon's 2560 B stack.
        if (!s_completing.exchange(true)) {
            if (xTaskCreate([](void *) {
                s_required = false;
                app_registry_complete_setup();
                s_completing = false;
                vTaskDelete(nullptr);
            }, "setup_done", 8192, nullptr, 4, nullptr) != pdPASS) s_completing = false;
        }
        return;
    }
    if (bsp_lvgl_lock(50)) {
        if(s_screen&&lv_tick_get()-s_battery_tick>=5000){ui_pixel_battery_set(&s_battery,bsp_battery_soc());s_battery_tick=lv_tick_get();}
        if (s_status) ui_pixel_label_set_text(s_status, home_upload_busy() ? PASSPORT_TR("Connecting, keep AP", "Connecting, keep AP") :
                    home_upload_network_verified() ? PASSPORT_TR("Online! Finish on phone", "Online! Finish on phone") :
                    home_upload_active() ? PASSPORT_TR("Keep Wi-Fi if no internet", "Keep Wi-Fi if no internet") : PASSPORT_TR("Failed - OK to retry", "Failed - OK to retry"));
        bsp_lvgl_unlock();
    }
}

const passport_app_t g_wifi_app = {
    .id = APP_ID_WIFI, .name = PASSPORT_TR("Phone Setup", "Phone Setup"), .en_name = "PHONE SETUP",
    .desc = PASSPORT_TR("Wi-Fi, profile & card", "Wi-Fi, profile & card"), .tag = "SYSTEM", .theme_color = 0x181B1C,
    .init = wifi_setup_init, .start = wifi_setup_start,
    .stop = wifi_setup_stop, .on_key = wifi_setup_on_key,
    .key = "wifi", .in_launcher = false, .openable = false, .allow_toast = true,
};
