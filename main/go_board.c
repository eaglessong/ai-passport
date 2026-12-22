#include "go_board.h"

// Resolve taps on release so a long press never also plays the short action.
bool go_key(go_input_t *key, go_action_t tap, bool long_press, int64_t now, go_action_t *out)
{
    if (!long_press) {
        bool short_press = !key->held;
        key->held = false;
        *out = tap;
        return short_press;
    }
    key->held = true;
    key->action = tap == GO_CONFIRM ? GO_MENU : (tap == GO_RIGHT ? GO_LEFT : GO_UP);
    key->repeat_ms = now + 300;
    *out = key->action;
    return true;
}

bool go_repeat(go_input_t *key, int64_t now, go_action_t *out)
{
    if (!key->held || key->action == GO_MENU || now < key->repeat_ms) return false;
    key->repeat_ms = now + 170;
    *out = key->action;
    return true;
}

static bool same_point(go_point_t a, go_point_t b)
{
    return a.x == b.x && a.y == b.y;
}

// Transpose before reflecting either axis to cover all eight symmetries.
go_point_t go_transform(const go_game_t *game, go_point_t point)
{
    unsigned symmetry = game->progress.orientation;
    if (symmetry & 4) point = (go_point_t){point.y, point.x};
    if (symmetry & 1) point.x = game->lines + 1 - point.x;
    if (symmetry & 2) point.y = game->lines + 1 - point.y;
    return point;
}

bool go_occupied(const go_game_t *game, go_point_t point)
{
    const go_stone_t *groups[] = {game->problem->black, game->problem->white};
    for (int i = 0; i < 2; ++i) {
        for (const go_stone_t *s = groups[i]; s->point.x; ++s) {
            if (same_point(go_transform(game, s->point), point)) return true;
        }
    }
    return false;
}

static uint64_t bit(int index)
{
    return UINT64_C(1) << index;
}

static uint32_t draw(go_game_t *game)
{
    uint32_t x = game->random;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    game->random = x;
    return x;
}

static void include_point(go_game_t *game, go_point_t point)
{
    if (point.x > game->lines) game->lines = point.x;
    if (point.y > game->lines) game->lines = point.y;
}

static void show_problem(go_game_t *game)
{
    const go_problem_t *problem = &go_problems[game->progress.index];
    game->problem = problem;
    game->lines = GO_MIN_LINES;
    include_point(game, problem->answer);
    const go_stone_t *groups[] = {problem->black, problem->white};
    for (int i = 0; i < 2; ++i) {
        for (const go_stone_t *s = groups[i]; s->point.x; ++s) {
            include_point(game, s->point);
        }
    }
    game->spacing = (GO_SIZE - 16) / game->lines;
    game->answer = go_transform(game, problem->answer);
    game->result = GO_SELECT;
    if (game->progress.completed) {
        game->cursor = game->answer;
        game->result = GO_CORRECT;
        return;
    }
    for (int i = 0; i < game->lines * game->lines; ++i) {
        go_point_t point = {1 + i % game->lines, 1 + i / game->lines};
        game->cursor = go_transform(game, point);
        if (!go_occupied(game, game->cursor)) break;
    }
}

void go_start(go_game_t *game)
{
    *game = (go_game_t){.random = 1};
    show_problem(game);
}

bool go_restore(go_game_t *game, const go_progress_t *saved)
{
    if (saved->index >= go_problem_count || saved->bookmark >= go_problem_count ||
        saved->mode > REVIEW || saved->orientation > 7 || saved->hints > 4 ||
        saved->rotate > 1 || saved->muted > 1 || saved->chinese > 1 ||
        saved->completed > 1 || saved->missed > 1 ||
        (!saved->rotate && saved->orientation) ||
        (saved->mode == REVIEW && !saved->completed && !(saved->mistakes & bit(saved->index)))) {
        return false;
    }
    game->progress = *saved;
    show_problem(game);
    return true;
}

static void load_problem(go_game_t *game, int index)
{
    go_progress_t *p = &game->progress;
    p->index = index;
    if (p->mode == PRACTICE) p->bookmark = index;
    p->completed = p->hints = p->missed = 0;
    p->orientation = p->rotate ? draw(game) % 8 : 0;
    show_problem(game);
}

static void next_problem(go_game_t *game)
{
    go_progress_t *p = &game->progress;
    if (p->mode == REVIEW && !p->mistakes) {
        p->mode = PRACTICE;
        load_problem(game, p->bookmark);
        return;
    }
    int index = (p->index + 1) % go_problem_count;
    if (p->mode == REVIEW) {
        while (!(p->mistakes & bit(index))) index = (index + 1) % go_problem_count;
    } else if (p->mode == SHUFFLE) {
        if (!p->remaining) p->remaining = UINT64_MAX;
        uint64_t choices = p->remaining;
        if (choices == UINT64_MAX) choices &= ~bit(p->index);
        int rank = draw(game) % __builtin_popcountll(choices);
        while (rank-- > 0) choices &= choices - 1;
        index = __builtin_ctzll(choices);
        p->remaining &= ~bit(index);
    }
    load_problem(game, index);
}

static void choose(go_game_t *game)
{
    go_progress_t *p = &game->progress;
    game->menu = false;
    switch (game->option) {
    case HINT:
        if (p->completed || p->hints == 4) {
            game->menu = true;
            break;
        }
        ++p->hints;
        p->mistakes |= bit(p->index);
        game->result = GO_SELECT;
        break;
    case SKIP:
        next_problem(game);
        break;
    case MODE:
        if (p->mode == PRACTICE) {
            p->mode = SHUFFLE;
            p->remaining = 0;
            next_problem(game);
        } else {
            p->mode = PRACTICE;
            load_problem(game, p->bookmark);
        }
        break;
    case MISTAKES:
        if (p->mistakes) {
            p->mode = REVIEW;
            next_problem(game);
        } else {
            game->menu = true;
        }
        break;
    case ROTATE:
        p->rotate ^= 1;
        p->orientation = p->rotate ? 1 + draw(game) % 7 : 0;
        show_problem(game);
        break;
    case SOUND:
        p->muted ^= 1;
        game->menu = true;
        break;
    case LANGUAGE:
        p->chinese ^= 1;
        game->menu = true;
        break;
    default:
        break;
    }
}

int go_rating(const go_game_t *game)
{
    if (game->result != GO_CORRECT || game->progress.hints == 4) return 0;
    if (game->progress.hints) return 1;
    return game->progress.missed ? 2 : 3;
}

int go_candidates(const go_game_t *game, go_point_t out[3])
{
    out[0] = game->answer;
    int count = 1;
    for (int delta = 1; delta < game->lines && count < 3; ++delta) {
        for (int sign = -1; sign <= 1 && count < 3; sign += 2) {
            int column = game->answer.x + sign * delta;
            if (column < 1 || column > game->lines) continue;
            go_point_t point = {column, game->answer.y};
            if (!go_occupied(game, point)) out[count++] = point;
        }
    }
    return count;
}

void go_play(go_game_t *game, go_action_t action)
{
    go_progress_t *p = &game->progress;
    if (action == GO_MENU) {
        game->menu = !game->menu;
        game->option = RESUME;
        return;
    }
    if (game->menu) {
        if (action == GO_CONFIRM) {
            choose(game);
        } else {
            int step = (action == GO_RIGHT || action == GO_LEFT) ? -1 : 1;
            game->option = (game->option + MENU_COUNT + step) % MENU_COUNT;
        }
        return;
    }
    if (p->completed) {
        if (action == GO_CONFIRM) next_problem(game);
        return;
    }
    if (action == GO_CONFIRM) {
        if (go_occupied(game, game->cursor)) {
            game->result = GO_OCCUPIED;
        } else if (same_point(game->cursor, game->answer)) {
            game->result = GO_CORRECT;
            p->completed = 1;
            p->solved |= bit(p->index);
            if (!p->missed && !p->hints) p->mistakes &= ~bit(p->index);
        } else {
            game->result = GO_WRONG;
            p->missed = 1;
            p->mistakes |= bit(p->index);
        }
        return;
    }
    game->result = GO_SELECT;
    bool horizontal = action == GO_RIGHT || action == GO_LEFT;
    uint8_t *axis = horizontal ? &game->cursor.x : &game->cursor.y;
    int step = (action == GO_RIGHT || action == GO_UP) ? 1 : -1;
    *axis = 1 + (*axis - 1 + game->lines + step) % game->lines;
}

int go_x(const go_game_t *game, int column)
{
    int margin = (GO_SIZE - (game->lines - 1) * game->spacing) / 2;
    return margin + (column - 1) * game->spacing;
}

int go_y(const go_game_t *game, int row)
{
    return GO_SIZE - go_x(game, row);
}
