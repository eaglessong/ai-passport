#include "bsp_audio.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_pins.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "go_view.h"
#include "nvs_flash.h"
#include <math.h>
#include <string.h>

_Static_assert(GO_SIZE == BSP_LCD_W && BSP_LCD_H == 320, "Portrait screen required");

static const char *TAG = "tesuji";
static const char *SAVE_KEY = "progress_v1";
static nvs_handle_t storage;
static TaskHandle_t sound_task;

typedef struct {
    go_action_t action;
    bool long_press;
} key_event_t;

static bool open_progress(go_game_t *game)
{
    if (nvs_flash_init() != ESP_OK || nvs_open("tesuji", NVS_READWRITE, &storage) != ESP_OK) {
        ESP_LOGW(TAG, "Progress storage unavailable");
        return false;
    }
    go_progress_t saved;
    size_t size = sizeof(saved);
    esp_err_t err = nvs_get_blob(storage, SAVE_KEY, &saved, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) return true;
    if (err == ESP_OK && size == sizeof(saved) && go_restore(game, &saved)) return true;
    ESP_LOGW(TAG, "Cannot load progress");
    return false;
}

static bool save_progress(const go_progress_t *progress)
{
    if (!storage) return false;
    esp_err_t err = nvs_set_blob(storage, SAVE_KEY, progress, sizeof(*progress));
    if (err == ESP_OK) err = nvs_commit(storage);
    if (err != ESP_OK) ESP_LOGW(TAG, "Save failed: %s", esp_err_to_name(err));
    return err == ESP_OK;
}

static void play_clicks(void *arg)
{
    // Two damped resonances produce a short board tap at 16 kHz.
    static int16_t samples[960];
    float amplitude = 12500.0f;
    for (int i = 0; i < 960; ++i) {
        samples[i] = amplitude * (sinf(0.41f * i) + 0.55f * sinf(0.96f * i));
        amplitude *= 0.991f;
    }
    bool ready = false;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (!ready) {
            if (bsp_audio_init() != ESP_OK || bsp_audio_set_format(16000, 16, 1) != ESP_OK) {
                ESP_LOGW(TAG, "Audio unavailable");
                continue;
            }
            bsp_audio_set_volume(55);
            ready = true;
        }
        if (bsp_audio_write(samples, sizeof(samples)) != ESP_OK) ready = false;
    }
}

static void on_key(bsp_btn_t button, bsp_btn_ev_t event, void *user)
{
    if (event != BSP_BTN_LONG && event != BSP_BTN_RELEASE) return;
    key_event_t key = {.long_press = event == BSP_BTN_LONG};
    switch (button) {
    case BSP_BTN_UP: key.action = GO_RIGHT; break;
    case BSP_BTN_DOWN: key.action = GO_DOWN; break;
    case BSP_BTN_OK: key.action = GO_CONFIRM; break;
    default: return;
    }
    xQueueSend((QueueHandle_t)user, &key, 0);
}

static void render(const go_game_t *game, bool rebuild, bool save_error)
{
    ESP_ERROR_CHECK(bsp_lvgl_lock(0) ? ESP_OK : ESP_FAIL);
    go_view_draw(game, rebuild, save_error);
    bsp_lvgl_unlock();
}

void app_main(void)
{
    go_game_t game;
    go_start(&game);
    game.random = esp_random() | 1;
    bool save_error = !open_progress(&game);
    QueueHandle_t keys = xQueueCreate(16, sizeof(key_event_t));
    ESP_ERROR_CHECK(keys ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(bsp_display_init());
    ESP_ERROR_CHECK(bsp_lvgl_init() ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(bsp_lvgl_lock(0) ? ESP_OK : ESP_FAIL);
    go_view_init();
    go_view_draw(&game, true, save_error);
    bsp_lvgl_unlock();
    bsp_display_backlight(100);
    if (xTaskCreate(play_clicks, "stones", 4096, NULL, 4, &sound_task) != pdPASS) {
        ESP_LOGW(TAG, "Audio worker unavailable");
    }
    ESP_ERROR_CHECK(bsp_button_init(on_key, keys));

    go_input_t input = {0};
    int64_t clear_at = 0;
    for (;;) {
        key_event_t key;
        go_action_t action;
        bool timed = clear_at || (input.held && input.action != GO_MENU);
        bool received = xQueueReceive(keys, &key, timed ? pdMS_TO_TICKS(20) : portMAX_DELAY);
        int64_t now = esp_timer_get_time() / 1000;
        bool acted = received ? go_key(&input, key.action, key.long_press, now, &action)
                              : go_repeat(&input, now, &action);
        if (!acted) {
            if (clear_at && now >= clear_at) {
                clear_at = 0;
                game.result = GO_SELECT;
                render(&game, false, save_error);
            }
            continue;
        }
        bool was_menu = game.menu;
        bool attempted = !was_menu && !game.progress.completed && action == GO_CONFIRM;
        go_progress_t before = game.progress;
        if (game.result == GO_WRONG) game.result = GO_SELECT;
        go_play(&game, action);
        clear_at = game.result == GO_WRONG ? now + 650 : 0;
        if (attempted && game.result != GO_OCCUPIED && !game.progress.muted && sound_task) {
            xTaskNotifyGive(sound_task);
        }
        bool rebuild = was_menu || before.completed != game.progress.completed ||
                       before.index != game.progress.index;
        render(&game, rebuild, save_error);
        if (memcmp(&before, &game.progress, sizeof(before)) != 0) {
            save_error = !save_progress(&game.progress);
        }
    }
}
