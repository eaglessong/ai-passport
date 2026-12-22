#include "go_view.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(tesuji_zh_16);

static lv_obj_t *title, *board, *hint, *cursor, *marker, *panel;
static lv_obj_t *rows[MENU_COUNT];
static lv_obj_t *focus;
static const lv_font_t *font;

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

static void label(lv_obj_t *obj, const char *text, uint32_t color)
{
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_text(obj, text);
}

static const char *objective(const go_game_t *game)
{
    const char *goal = game->problem->goal;
    if (!game->progress.chinese) return goal;
    if (!strcmp(goal, "Black: live")) return "黑先做活";
    if (!strcmp(goal, "Black: live (ko OK)")) return "黑先做活 可打劫";
    if (!strcmp(goal, "Black: kill")) return "黑先杀白";
    if (!strcmp(goal, "Black: kill (ko OK)")) return "黑先杀白 可打劫";
    if (!strcmp(goal, "Black: save + kill")) return "黑先救子杀白";
    if (!strcmp(goal, "Black: save marked")) return "黑先救标记子";
    return "黑先 最大收益";
}

void go_view_init(void)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x123730), 0);
    title = lv_label_create(screen);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);
    board = rectangle(screen, 0, 40, GO_SIZE, GO_SIZE, 0xeebf78);
    hint = lv_label_create(screen);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -10);
    panel = rectangle(screen, 0, 40, GO_SIZE, GO_SIZE, 0xfff3d9);
    focus = rectangle(panel, 8, 0, 224, 28, 0x166454);
    lv_obj_set_style_radius(focus, 6, 0);
    for (int i = 0; i < MENU_COUNT; ++i) {
        rows[i] = lv_label_create(panel);
        lv_obj_align(rows[i], LV_ALIGN_LEFT_MID, 20, i * 29 - 102);
    }
}

static void draw_menu(const go_game_t *game, bool save_error)
{
    const go_progress_t *p = &game->progress;
    bool zh = p->chinese;
    char text[72];
    snprintf(text, sizeof(text), zh ? "已解 %d / 64" : "Solved   %d / 64", __builtin_popcountll(p->solved));
    label(title, text, 0xfff5df);
    lv_obj_set_y(focus, 4 + 29 * game->option);
    char review[48];
    snprintf(review, sizeof(review), zh ? "复习错题   %d" : "Review mistakes   %d", __builtin_popcountll(p->mistakes));
    const char *options[MENU_COUNT] = {
        [RESUME] = zh ? "继续" : "Resume",
        [HINT] = zh ? "提示" : "Hint",
        [SKIP] = zh ? "下一题" : "Skip puzzle",
        [MODE] = zh ? "随机练习" : "Shuffle puzzles",
        [MISTAKES] = review,
        [ROTATE] = zh ? "随机方向" : "Random orientation",
        [SOUND] = zh ? "落子音效" : "Stone sound",
        [LANGUAGE] = zh ? "English" : "中文",
    };
    if (p->mode != PRACTICE) options[MODE] = zh ? "返回顺序练习" : "Back to practice";
    for (int i = 0; i < MENU_COUNT; ++i) {
        const char *value = "";
        if (i == ROTATE || i == SOUND) {
            bool on = i == ROTATE ? p->rotate : !p->muted;
            value = zh ? (on ? "开" : "关") : (on ? "On" : "Off");
        }
        snprintf(text, sizeof(text), "%s  %s", options[i], value);
        bool disabled = (i == MISTAKES && !p->mistakes) || (i == HINT && (p->completed || p->hints == 4));
        uint32_t color = i == (int)game->option ? 0xffffff : (disabled ? 0x827969 : 0x123730);
        label(rows[i], text, color);
        if (i == LANGUAGE) lv_obj_set_style_text_font(rows[i], &tesuji_zh_16, 0);
    }
    const char *help = zh ? "上下选择   OK 确认" : "UP / DOWN    OK Select";
    if (game->option == MISTAKES && !p->mistakes) help = zh ? "暂无错题" : "No mistakes to review";
    if (game->option == HINT && p->completed) help = zh ? "本题已解" : "Already solved";
    if (game->option == HINT && !p->completed) {
        const char *levels[] = {"Show area", "Show row", "Show candidates", "Reveal answer", "Answer shown"};
        const char *levels_zh[] = {"提示区域", "提示行", "提示候选点", "显示答案", "已显示答案"};
        help = zh ? levels_zh[p->hints] : levels[p->hints];
    }
    if (save_error) help = zh ? "无法保存" : "Save unavailable";
    label(hint, help, 0xfff5df);
}

static void draw_stones(const go_game_t *game, const go_stone_t *stones, bool light)
{
    int size = game->spacing - 2;
    for (const go_stone_t *s = stones; s->point.x; ++s) {
        go_point_t pos = go_transform(game, s->point);
        int x = go_x(game, pos.x) - size / 2;
        int y = go_y(game, pos.y) - size / 2;
        lv_obj_t *obj = rectangle(board, x, y, size, size, light ? 0xfffef7 : 0x47494d);
        lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_grad_color(obj, lv_color_hex(light ? 0xe2dece : 0x090b10), 0);
        lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_border_width(obj, 1, 0);
        lv_obj_set_style_border_color(obj, lv_color_hex(light ? 0x937349 : 0x090b10), 0);
        uint32_t ink = light ? 0x121212 : 0xffffff;
        if (s->mark == 'T') {
            lv_obj_t *mark = lv_label_create(obj);
            lv_obj_set_style_text_font(mark, &lv_font_montserrat_14, 0);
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

static void draw_hints(const go_game_t *game)
{
    int level = game->progress.hints;
    if (!level || game->progress.completed) return;
    int step = game->spacing;
    if (level <= 2) {
        int middle = game->lines / 2;
        int x = level == 2 ? 1 : (game->answer.x > middle ? middle + 1 : 1);
        int y = level == 2 ? game->answer.y : (game->answer.y > middle ? game->lines : middle);
        int w = level == 2 ? game->lines : (x == 1 ? middle : game->lines - middle);
        int h = level == 2 ? 1 : (y == middle ? middle : game->lines - middle);
        lv_obj_t *area = rectangle(board, go_x(game, x) - step / 2, go_y(game, y) - step / 2,
                                   w * step, h * step, 0x00a9bf);
        lv_obj_set_style_bg_opa(area, LV_OPA_40, 0);
        return;
    }
    go_point_t points[3];
    int count = go_candidates(game, points);
    if (level == 4) count = 1;
    for (int i = 0; i < count; ++i) {
        int x = go_x(game, points[i].x), y = go_y(game, points[i].y);
        lv_obj_t *dot = rectangle(board, x - 6, y - 6, 13, 13, 0x007891);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    }
}

static void draw_problem(const go_game_t *game)
{
    lv_obj_clean(board);
    int left = go_x(game, 1), bottom = go_y(game, 1);
    bool right_edge = game->progress.orientation & 1;
    bool top_edge = game->progress.orientation & 2;
    int end = GO_SIZE - left;
    for (int i = 1; i <= game->lines; ++i) {
        int x = go_x(game, i), y = go_y(game, i);
        int vertical = i == (right_edge ? game->lines : 1) ? 2 : 1;
        int horizontal = i == (top_edge ? game->lines : 1) ? 2 : 1;
        rectangle(board, x, top_edge ? go_y(game, game->lines) : 0, vertical,
                  top_edge ? GO_SIZE - go_y(game, game->lines) : bottom + 2, 0x543414);
        rectangle(board, right_edge ? 0 : left, y, right_edge ? go_x(game, game->lines) + 2 : end,
                  horizontal, 0x543414);
    }
    for (int col = 4; col <= game->lines; col += 6) {
        for (int row = 4; row <= game->lines; row += 6) {
            go_point_t star = go_transform(game, (go_point_t){col, row});
            lv_obj_t *dot = rectangle(board, go_x(game, star.x) - 3, go_y(game, star.y) - 3, 7, 7, 0x543414);
            lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        }
    }
    draw_hints(game);
    draw_stones(game, game->problem->black, false);
    draw_stones(game, game->problem->white, true);
    cursor = rectangle(board, 0, 0, game->spacing, game->spacing, 0x161b22);
    lv_obj_set_style_radius(cursor, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(cursor, 2, 0);
    marker = lv_label_create(cursor);
    lv_obj_set_style_text_font(marker, &lv_font_montserrat_14, 0);
    lv_obj_center(marker);
}

void go_view_draw(const go_game_t *game, bool rebuild, bool save_error)
{
    bool zh = game->progress.chinese;
    font = zh ? &tesuji_zh_16 : &lv_font_montserrat_14;
    if (game->menu) {
        lv_obj_remove_flag(panel, LV_OBJ_FLAG_HIDDEN);
        draw_menu(game, save_error);
        return;
    }
    lv_obj_add_flag(panel, LV_OBJ_FLAG_HIDDEN);
    if (rebuild) draw_problem(game);
    char text[72];
    snprintf(text, sizeof(text), "#%02d    %s", game->problem->id, objective(game));
    label(title, text, 0xfff5df);
    bool correct = game->result == GO_CORRECT;
    bool wrong = game->result == GO_WRONG;
    int x = go_x(game, game->cursor.x), y = go_y(game, game->cursor.y);
    lv_obj_set_pos(cursor, x - game->spacing / 2, y - game->spacing / 2);
    lv_obj_set_style_bg_opa(cursor, correct || wrong ? LV_OPA_COVER : LV_OPA_30, 0);
    lv_obj_set_style_border_color(cursor, lv_color_hex(correct ? 0x00c580 : 0xc42712), 0);
    lv_label_set_text_static(marker, correct ? LV_SYMBOL_OK : (wrong ? LV_SYMBOL_CLOSE : ""));
    lv_obj_set_style_text_color(marker, lv_color_hex(correct ? 0x95ffbc : 0xff6969), 0);
    const char *help = zh ? "OK 落子   长按 OK 菜单" : "OK Play    Hold OK Menu";
    if (game->progress.mode == SHUFFLE) help = zh ? "随机练习   长按 OK 菜单" : "Shuffle    Hold OK Menu";
    if (game->progress.mode == REVIEW) help = zh ? "错题复习   长按 OK 菜单" : "Review    Hold OK Menu";
    if (game->progress.hints) help = zh ? "蓝色提示   OK 落子" : "Blue hint    OK Play";
    if (game->result == GO_OCCUPIED) help = zh ? "此处有子" : "Occupied";
    if (wrong) help = zh ? "再试一次" : "Try again";
    if (correct) {
        const char *stars[] = {"", "*", "**", "***"};
        snprintf(text, sizeof(text), zh ? "答对了 %s   OK 下一题" : "Correct %s   OK Next", stars[go_rating(game)]);
        help = text;
    }
    label(hint, help, correct ? 0x95ffbc : 0xfff5df);
}
