#include "hal.h"

#define GRID_W 40
#define GRID_H 30
#define CELL_PX 4
#define MAX_LEN 480
#define STEP_FRAMES 6

#define COL_BG     0x00u
#define COL_BORDER 0x03u
#define COL_SNAKE  0x1Cu
#define COL_HEAD   0xFFu
#define COL_FOOD   0xE0u
#define COL_TEXT   0xFFu

typedef enum {
    ST_MENU = 0,
    ST_PLAY,
    ST_GAMEOVER
} state_t;

typedef struct {
    int x;
    int y;
} cell_t;

typedef struct {
    state_t state;
    cell_t body[MAX_LEN];
    int head;
    int tail;
    int len;
    int dir_x;
    int dir_y;
    cell_t food;
    int score;
    int move_tick;
    int need_redraw;
} game_t;

static int is_on_snake(const game_t *g, int gx, int gy) {
    int idx = g->tail;
    for (int i = 0; i < g->len; i++) {
        if (g->body[idx].x == gx && g->body[idx].y == gy) {
            return 1;
        }
        idx++;
        if (idx >= MAX_LEN) idx = 0;
    }
    return 0;
}

static void spawn_food(game_t *g) {
    for (int attempt = 0; attempt < 256; attempt++) {
        uint16_t r = rand16();
        int gx = 1 + (int)(r & 31u);
        int gy = 1 + (int)((r >> 8) & 31u);
        if (gx < (GRID_W - 1) && gy < (GRID_H - 1) && !is_on_snake(g, gx, gy)) {
            g->food.x = gx;
            g->food.y = gy;
            return;
        }
    }
    for (int y = 1; y < (GRID_H - 1); y++) {
        for (int x = 1; x < (GRID_W - 1); x++) {
            if (!is_on_snake(g, x, y)) {
                g->food.x = x;
                g->food.y = y;
                return;
            }
        }
    }
}

static void game_init(game_t *g) {
    g->state = ST_MENU;
    g->len = 3;
    g->tail = 0;
    g->head = 2;
    g->body[0].x = 18; g->body[0].y = 15;
    g->body[1].x = 19; g->body[1].y = 15;
    g->body[2].x = 20; g->body[2].y = 15;
    g->dir_x = 1;
    g->dir_y = 0;
    g->score = 0;
    g->move_tick = 0;
    g->need_redraw = 1;
    spawn_food(g);
    score_show(0, 0);
}

static void game_input(game_t *g) {
    if (g->state == ST_MENU) {
        if (key_pressed(KEY_ENTER) || key_pressed(KEY_SPACE)) {
            g->state = ST_PLAY;
            g->need_redraw = 1;
        }
        return;
    }

    if (g->state == ST_GAMEOVER) {
        if (key_pressed(KEY_ENTER) || key_pressed(KEY_SPACE)) {
            game_init(g);
            g->state = ST_PLAY;
            g->need_redraw = 1;
        }
        return;
    }

    int next_x = g->dir_x;
    int next_y = g->dir_y;

    if ((key_down(KEY_UP) || key_down(KEY_W)) && g->dir_y != 1) {
        next_x = 0;
        next_y = -1;
    } else if ((key_down(KEY_DOWN) || key_down(KEY_S)) && g->dir_y != -1) {
        next_x = 0;
        next_y = 1;
    } else if ((key_down(KEY_LEFT) || key_down(KEY_A)) && g->dir_x != 1) {
        next_x = -1;
        next_y = 0;
    } else if ((key_down(KEY_RIGHT) || key_down(KEY_D)) && g->dir_x != -1) {
        next_x = 1;
        next_y = 0;
    }

    g->dir_x = next_x;
    g->dir_y = next_y;
}

static void draw_cell(int gx, int gy, uint8_t col) {
    fb_rect(gx << 2, gy << 2, CELL_PX, CELL_PX, col);
}

static void draw_border_box(void) {
    /* Kotak pembatas di tepi arena (1 sel = 4 px -> x: 4..155, y: 4..115) */
    fb_frame(CELL_PX, CELL_PX, (GRID_W - 2) << 2, (GRID_H - 2) << 2, COL_BORDER);
}

static void game_update(game_t *g) {
    if (g->state != ST_PLAY) {
        return;
    }

    g->move_tick++;
    if (g->move_tick < STEP_FRAMES) {
        return;
    }
    g->move_tick = 0;

    int nx = g->body[g->head].x + g->dir_x;
    int ny = g->body[g->head].y + g->dir_y;

    /* Menabrak kotak pembatas di baris/kolom tepi */
    if (nx < 1 || nx >= (GRID_W - 1) || ny < 1 || ny >= (GRID_H - 1)) {
        g->state = ST_GAMEOVER;
        g->need_redraw = 1;
        return;
    }

    int ate = (nx == g->food.x && ny == g->food.y);
    int check_len = ate ? g->len : (g->len - 1);
    int idx = g->tail;
    for (int i = 0; i < check_len; i++) {
        if (g->body[idx].x == nx && g->body[idx].y == ny) {
            g->state = ST_GAMEOVER;
            g->need_redraw = 1;
            return;
        }
        idx++;
        if (idx >= MAX_LEN) idx = 0;
    }

    int new_head = g->head + 1;
    if (new_head >= MAX_LEN) new_head = 0;
    g->body[new_head].x = nx;
    g->body[new_head].y = ny;
    g->head = new_head;

    if (ate) {
        if (g->len < MAX_LEN) {
            g->len++;
        }
        g->score++;
        if (g->score > 99) g->score = 99;
        score_show(g->score, 0);
        spawn_food(g);
    } else {
        int old_tail = g->tail;
        draw_cell(g->body[old_tail].x, g->body[old_tail].y, COL_BG);
        g->tail++;
        if (g->tail >= MAX_LEN) g->tail = 0;
    }

    draw_cell(g->food.x, g->food.y, COL_FOOD);
}

static void draw_snake_cells(const game_t *g) {
    int idx = g->tail;
    for (int i = 0; i < g->len; i++) {
        uint8_t c = (i == g->len - 1) ? COL_HEAD : COL_SNAKE;
        draw_cell(g->body[idx].x, g->body[idx].y, c);
        idx++;
        if (idx >= MAX_LEN) idx = 0;
    }
}

static void game_draw(game_t *g) {
    if (g->state == ST_MENU) {
        if (g->need_redraw) {
            fb_clear(COL_BG);
            draw_border_box();
            fb_text_big(32, 32, "SNAKE", COL_SNAKE, 2);
            fb_text(22, 66, "TEKAN ENTER MULAI", COL_TEXT);
            fb_text(16, 80, "WASD / PANAH GERAK", COL_TEXT);
            g->need_redraw = 0;
        }
        return;
    }

    if (g->state == ST_GAMEOVER) {
        if (g->need_redraw) {
            fb_clear(COL_BG);
            draw_border_box();
            fb_text_big(14, 30, "GAME OVER", COL_FOOD, 2);
            fb_text(34, 62, "SKOR", COL_TEXT);
            fb_number(70, 62, g->score, COL_HEAD);
            fb_text(14, 82, "ENTER MAIN LAGI", COL_TEXT);
            g->need_redraw = 0;
        }
        return;
    }

    if (g->need_redraw) {
        fb_clear(COL_BG);
        draw_border_box();
        draw_cell(g->food.x, g->food.y, COL_FOOD);
        g->need_redraw = 0;
    }

    draw_snake_cells(g);
}

int main(void) {
    game_t g;
    hal_init();
    game_init(&g);

    for (;;) {
        wait_vsync();
        game_input(&g);
        game_update(&g);
        game_draw(&g);
    }
}
