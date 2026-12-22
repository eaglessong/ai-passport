#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_pins.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "go_board.h"
#include "lvgl.h"

_Static_assert(GO_SIZE == BSP_LCD_W, "Board should fill the screen width");

static lv_obj_t *title;
static lv_obj_t *board;
static lv_obj_t *cursor;
static lv_obj_t *hint;

static lv_obj_t *rectangle(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    return obj;
}

static void draw_stones(const go_game_t *game, const go_stone_t *stones, bool light)
{
    int size = game->spacing - 2;
    for (const go_stone_t *s = stones; s->point.x; ++s) {
        int x = go_x(game, s->point.x) - size / 2;
        int y = go_y(game, s->point.y) - size / 2;
        lv_obj_t *obj = rectangle(board, x, y, size, size, light ? 0xfffef7 : 0x47494d);
        lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_grad_color(obj, lv_color_hex(light ? 0xe2dece : 0x090b10), 0);
        lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_border_width(obj, 1, 0);
        lv_obj_set_style_border_color(obj, lv_color_hex(light ? 0x937349 : 0x090b10), 0);
        uint32_t ink = light ? 0x121212 : 0xffffff;
        if (s->mark == 'T') {
            lv_obj_t *mark = lv_label_create(obj);
            lv_label_set_text_static(mark, LV_SYMBOL_UP);
            lv_obj_set_style_text_color(mark, lv_color_hex(ink), 0);
            lv_obj_center(mark);
        } else if (s->mark == 'D') {
            lv_obj_t *mark = rectangle(obj, 0, 0, 7, 7, ink);
            lv_obj_set_style_radius(mark, LV_RADIUS_CIRCLE, 0);
            lv_obj_center(mark);
        }
    }
}

static void create_screen(void)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x123730), 0);
    lv_obj_set_style_text_color(screen, lv_color_hex(0xfff5df), 0);
    lv_obj_set_style_text_font(screen, &lv_font_montserrat_14, 0);
    title = lv_label_create(screen);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 12);
    board = rectangle(screen, 0, (BSP_LCD_H - GO_SIZE) / 2, GO_SIZE, GO_SIZE, 0xeebf78);
    hint = lv_label_create(screen);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -12);
}

static void draw_problem(const go_game_t *game)
{
    lv_label_set_text_fmt(title, "#%02d    %s", game->problem->id, game->problem->goal);
    lv_obj_clean(board);
    const uint32_t ink = 0x543414;
    for (int i = 1; i <= game->lines; ++i) {
        int width = i == 1 ? 2 : 1;
        rectangle(board, go_x(game, i), 0, width, go_y(game, 1) + 2, ink);
        rectangle(board, go_x(game, 1), go_y(game, i), GO_SIZE - go_x(game, 1), width, ink);
    }
    for (int column = 4; column <= game->lines; column += 6) {
        for (int row = 4; row <= game->lines; row += 6) {
            lv_obj_t *dot = rectangle(board, go_x(game, column) - 3, go_y(game, row) - 3, 7, 7, ink);
            lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        }
    }
    draw_stones(game, game->problem->black, false);
    draw_stones(game, game->problem->white, true);
    cursor = rectangle(board, 0, 0, game->spacing, game->spacing, 0xffffff);
    lv_obj_set_style_bg_opa(cursor, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cursor, 3, 0);
    lv_obj_set_style_radius(cursor, 5, 0);
}

static void draw_selection(const go_game_t *game)
{
    static const char *const prompts[] = {
        [GO_SELECT] = "UP " LV_SYMBOL_RIGHT "    DOWN " LV_SYMBOL_DOWN "    OK Check",
        [GO_OCCUPIED] = "Occupied - move cursor",
        [GO_WRONG] = "Incorrect - try again",
        [GO_CORRECT] = "Correct!    OK Next",
    };
    int x = go_x(game, game->cursor.x);
    int y = go_y(game, game->cursor.y);
    lv_obj_set_pos(cursor, x - game->spacing / 2, y - game->spacing / 2);
    bool correct = game->result == GO_CORRECT;
    lv_obj_set_style_border_color(cursor, lv_color_hex(correct ? 0x007049 : 0xc42712), 0);
    lv_label_set_text_static(hint, prompts[game->result]);
    lv_obj_set_style_text_color(hint, lv_color_hex(correct ? 0x95ffbc : 0xfff5df), 0);
}

static void on_key(bsp_btn_t button, bsp_btn_ev_t event, void *user)
{
    if (event != BSP_BTN_PRESS) return;
    go_action_t action;
    switch (button) {
    case BSP_BTN_UP: action = GO_RIGHT; break;
    case BSP_BTN_DOWN: action = GO_DOWN; break;
    case BSP_BTN_OK: action = GO_CONFIRM; break;
    default: return;
    }
    xQueueSend((QueueHandle_t)user, &action, 0);
}

void app_main(void)
{
    go_game_t game;
    go_start(&game);
    QueueHandle_t keys = xQueueCreate(12, sizeof(go_action_t));
    ESP_ERROR_CHECK(keys ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(bsp_display_init());
    ESP_ERROR_CHECK(bsp_lvgl_init() ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(bsp_lvgl_lock(1000) ? ESP_OK : ESP_ERR_TIMEOUT);
    create_screen();
    draw_problem(&game);
    draw_selection(&game);
    bsp_lvgl_unlock();
    bsp_display_backlight(100);
    ESP_ERROR_CHECK(bsp_button_init(on_key, keys));

    go_action_t action;
    for (;;) {
        if (xQueueReceive(keys, &action, portMAX_DELAY) != pdTRUE) continue;
        if (bsp_lvgl_lock(0)) {
            const go_problem_t *previous = game.problem;
            go_play(&game, action);
            if (game.problem != previous) draw_problem(&game);
            draw_selection(&game);
            bsp_lvgl_unlock();
        }
    }
}
