#include <assert.h>
#include <stdio.h>
#include "go_board.h"

static void check_point(go_point_t point)
{
    assert(point.x >= 1 && point.x <= GO_MAX_LINES);
    assert(point.y >= 1 && point.y <= GO_MAX_LINES);
}

static void check_problem(const go_problem_t *p)
{
    bool occupied[GO_MAX_LINES + 1][GO_MAX_LINES + 1] = {0};
    const go_stone_t *groups[] = {p->black, p->white};
    for (int i = 0; i < 2; ++i) {
        assert(groups[i][0].point.x);
        assert(!groups[i][GO_LIST_SIZE - 1].point.x);
        for (const go_stone_t *s = groups[i]; s->point.x; ++s) {
            go_point_t point = s->point;
            check_point(point);
            assert(!occupied[point.x][point.y]);
            occupied[point.x][point.y] = true;
        }
    }
    check_point(p->answer);
    assert(!occupied[p->answer.x][p->answer.y]);
}

static void check_play(go_game_t *game)
{
    assert(game->lines >= 8 && game->lines <= GO_MAX_LINES);
    int half = game->spacing / 2;
    assert(go_x(game, 1) >= half && go_x(game, game->lines) + half < GO_SIZE);
    assert(go_y(game, 1) + half < GO_SIZE && go_y(game, game->lines) >= half);
    int matches = 0, occupied = 0, wrong = 0;
    for (int row = 0; row < game->lines; ++row) {
        for (int col = 0; col < game->lines; ++col) {
            go_game_t trial = *game;
            go_play(&trial, GO_CONFIRM);
            if (trial.result == GO_CORRECT) {
                ++matches;
                assert(trial.cursor.x == game->problem->answer.x);
                assert(trial.cursor.y == game->problem->answer.y);
                go_play(&trial, GO_DOWN);
                assert(trial.result == GO_CORRECT);
            } else {
                if (trial.result == GO_OCCUPIED) ++occupied;
                if (trial.result == GO_WRONG) ++wrong;
                go_play(&trial, GO_RIGHT);
                assert(trial.result == GO_SELECT);
            }
            int x = game->cursor.x;
            go_play(game, GO_RIGHT);
            assert(game->cursor.x == (x == game->lines ? 1 : x + 1));
        }
        int y = game->cursor.y;
        go_play(game, GO_DOWN);
        assert(game->cursor.y == (y == 1 ? game->lines : y - 1));
    }
    assert(matches == 1 && occupied > 0 && wrong > 0);
    game->cursor = game->problem->answer;
    go_play(game, GO_CONFIRM);
    assert(game->result == GO_CORRECT);
    go_play(game, GO_CONFIRM);
    assert(game->result == GO_SELECT);
}

static void choose_option(go_game_t *game, go_option_t option)
{
    if (!game->menu) go_play(game, GO_MENU);
    game->option = option;
    go_play(game, GO_CONFIRM);
}

static void check_controls(void)
{
    go_input_t key = {0};
    go_action_t action;
    assert(go_key(&key, GO_CONFIRM, true, 0, &action) && action == GO_MENU);
    assert(!go_repeat(&key, 600, &action));
    assert(!go_key(&key, GO_CONFIRM, false, 700, &action));
    assert(go_key(&key, GO_CONFIRM, false, 800, &action) && action == GO_CONFIRM);
    assert(go_key(&key, GO_RIGHT, true, 900, &action) && action == GO_LEFT);
    assert(!go_repeat(&key, 1199, &action));
    assert(go_repeat(&key, 1200, &action) && action == GO_LEFT);
    assert(!go_key(&key, GO_RIGHT, false, 1220, &action));
    assert(!go_repeat(&key, 1500, &action));
    assert(go_key(&key, GO_DOWN, true, 1600, &action) && action == GO_UP);
    go_game_t game;
    go_start(&game);
    go_play(&game, GO_LEFT);
    assert(game.cursor.x == game.lines);
    go_play(&game, GO_UP);
    assert(game.cursor.y == 2);
    go_play(&game, GO_MENU);
    go_play(&game, GO_RIGHT);
    assert(game.option == LANGUAGE);
    go_play(&game, GO_DOWN);
    assert(game.option == RESUME);
}

static void check_training(void)
{
    go_game_t game;
    go_start(&game);
    choose_option(&game, MISTAKES);
    assert(game.menu && game.progress.mode == PRACTICE);
    choose_option(&game, RESUME);
    go_play(&game, GO_CONFIRM);
    assert(game.result == GO_WRONG && game.progress.mistakes == 1);
    game.cursor = game.answer;
    go_play(&game, GO_CONFIRM);
    assert(go_rating(&game) == 2 && game.progress.solved == 1);
    go_play(&game, GO_CONFIRM);
    assert(game.progress.index == 1);
    choose_option(&game, MISTAKES);
    assert(game.progress.mode == REVIEW && game.progress.index == 0);
    game.cursor = game.answer;
    go_play(&game, GO_CONFIRM);
    assert(go_rating(&game) == 3 && !game.progress.mistakes);
    go_play(&game, GO_CONFIRM);
    assert(game.progress.mode == PRACTICE && game.progress.index == 1);
    for (int i = 1; i <= 4; ++i) {
        choose_option(&game, HINT);
        assert(game.progress.hints == i && game.progress.mistakes == 2);
    }
    choose_option(&game, LANGUAGE);
    choose_option(&game, SOUND);
    choose_option(&game, ROTATE);
    assert(game.progress.orientation && game.progress.chinese && game.progress.muted);
    game.cursor = game.answer;
    go_play(&game, GO_CONFIRM);
    assert(go_rating(&game) == 0);
    go_progress_t saved = game.progress;
    go_start(&game);
    assert(go_restore(&game, &saved));
    assert(game.result == GO_CORRECT && game.progress.hints == 4);
    assert(game.progress.muted && game.progress.chinese && game.progress.mistakes == 2);
    saved.index = 64;
    assert(!go_restore(&game, &saved));
    saved.index = 0;
    saved.orientation = 8;
    assert(!go_restore(&game, &saved));
    choose_option(&game, MODE);
    uint64_t seen = 0;
    for (int i = 0; i < 64; ++i) {
        assert(game.progress.mode == SHUFFLE);
        uint64_t mask = UINT64_C(1) << game.progress.index;
        assert(!(seen & mask));
        seen |= mask;
        choose_option(&game, SKIP);
    }
    assert(seen == UINT64_MAX);
    choose_option(&game, MODE);
    assert(game.progress.index == 1 && game.progress.mode == PRACTICE);
}

static void check_symmetry(int index)
{
    for (int i = 0; i < 8; ++i) {
        go_progress_t saved = {.index = index, .rotate = 1, .orientation = i};
        go_game_t game = {0};
        assert(go_restore(&game, &saved));
        bool seen[GO_MAX_LINES + 1][GO_MAX_LINES + 1] = {0};
        for (int x = 1; x <= game.lines; ++x) {
            for (int y = 1; y <= game.lines; ++y) {
                go_point_t p = go_transform(&game, (go_point_t){x, y});
                assert(p.x && p.y && p.x <= game.lines && p.y <= game.lines);
                assert(!seen[p.x][p.y]);
                seen[p.x][p.y] = true;
            }
        }
        go_point_t points[3];
        int count = go_candidates(&game, points);
        assert(count >= 1 && count <= 3);
        for (int j = 0; j < count; ++j) {
            assert(points[j].y == game.answer.y && !go_occupied(&game, points[j]));
        }
        game.cursor = go_transform(&game, game.problem->white[0].point);
        go_play(&game, GO_CONFIRM);
        assert(game.result == GO_OCCUPIED && !game.progress.mistakes);
        game.cursor = points[0];
        go_play(&game, GO_CONFIRM);
        assert(game.result == GO_CORRECT);
    }
}

int main(void)
{
    assert(go_problem_count == 64);
    check_controls();
    check_training();
    // C1, reversed Q19, inverted D17 and transposed A2 respectively.
    const int ids[] = {1, 5, 19, 79};
    const go_point_t expected[] = {{3, 1}, {4, 1}, {4, 3}, {2, 1}};
    size_t sample = 0;
    go_game_t game;
    go_start(&game);
    for (size_t i = 0; i < go_problem_count; ++i) {
        const go_problem_t *p = &go_problems[i];
        assert(i == 0 || p->id > go_problems[i - 1].id);
        if (sample < 4 && p->id == ids[sample]) {
            assert(p->answer.x == expected[sample].x && p->answer.y == expected[sample].y);
            ++sample;
        }
        check_problem(p);
        check_symmetry(i);
        assert(game.problem == p);
        check_play(&game);
    }
    assert(sample == 4 && game.problem == go_problems);
    puts("Go: 64 problems, 512 orientations, controls, review, shuffle and restore PASS");
    return 0;
}
