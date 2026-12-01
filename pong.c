#include "pong.h"
#include <stdlib.h>
#include <string.h>

/* 3x5 digit font: 5 rows of 3 bits each */
static const uint8_t DIGITS[10][5] = {
    {7, 5, 5, 5, 7}, /* 0 */
    {2, 6, 2, 2, 7}, /* 1 */
    {7, 1, 7, 4, 7}, /* 2 */
    {7, 1, 7, 1, 7}, /* 3 */
    {5, 5, 7, 1, 1}, /* 4 */
    {7, 4, 7, 1, 7}, /* 5 */
    {7, 4, 7, 5, 7}, /* 6 */
    {7, 1, 1, 1, 1}, /* 7 */
    {7, 5, 7, 5, 7}, /* 8 */
    {7, 5, 7, 1, 7}, /* 9 */
};

static int clamp(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static void serve(Pong *g, int direction)
{
    g->bx = PONG_W / 2;
    g->by = PONG_H / 2;
    g->vx = direction;
    g->vy = (rand() % 3) - 1;
}

void pong_init(Pong *g, unsigned seed)
{
    srand(seed);
    g->score_l = g->score_r = 0;
    g->ly = g->ry = (PONG_H - PADDLE_H) / 2;
    serve(g, (rand() & 1) ? 1 : -1);
}

static void bounce(Pong *g, int hit_offset)
{
    g->vx = -g->vx;
    if (hit_offset < PADDLE_H / 3)
        g->vy = -1;
    else if (hit_offset >= PADDLE_H - PADDLE_H / 3)
        g->vy = 1;
    /* middle third keeps the current vy */
}

static void after_point(Pong *g, int serve_dir)
{
    if (g->score_l >= WIN_SCORE || g->score_r >= WIN_SCORE)
        g->score_l = g->score_r = 0;
    serve(g, serve_dir);
}

/* Write a pixel using game coordinates (x = 0 on the left); the output frame
 * has x = 0 on the right, so the x index is flipped here. */
static void put(uint8_t frame[PONG_H][PONG_W], int x, int y, uint8_t colour)
{
    frame[y][PONG_W - 1 - x] = colour;
}

static void draw_digit(uint8_t frame[PONG_H][PONG_W], int d,
                       int x0, int y0, uint8_t colour)
{
    for (int row = 0; row < 5; row++)
        for (int col = 0; col < 3; col++)
            if (DIGITS[d][row] & (4 >> col))
                put(frame, x0 + col, y0 + row, colour);
}

static void render(const Pong *g, uint8_t frame[PONG_H][PONG_W])
{
    memset(frame, COL_BLACK, PONG_H * PONG_W);

    for (int y = 0; y < PONG_H; y += 2)             /* dotted centre line */
        put(frame, PONG_W / 2, y, COL_GREEN);

    draw_digit(frame, g->score_l, 12, 1, COL_BLUE);
    draw_digit(frame, g->score_r, 17, 1, COL_RED);

    for (int i = 0; i < PADDLE_H; i++) {
        put(frame, LEFT_X,  g->ly + i, COL_BLUE);
        put(frame, RIGHT_X, g->ry + i, COL_RED);
    }

    put(frame, g->bx, g->by, COL_WHITE);
}

void pong_step(Pong *g, int left_dir, int right_dir,
               uint8_t frame[PONG_H][PONG_W])
{
    g->ly = clamp(g->ly + left_dir,  0, PONG_H - PADDLE_H);
    g->ry = clamp(g->ry + right_dir, 0, PONG_H - PADDLE_H);

    int ny = g->by + g->vy;
    if (ny < 0 || ny >= PONG_H) {
        g->vy = -g->vy;
        ny = g->by + g->vy;
    }
    int nx = g->bx + g->vx;

    if (g->vx < 0 && nx == LEFT_X && ny >= g->ly && ny < g->ly + PADDLE_H) {
        bounce(g, ny - g->ly);
        nx = g->bx + g->vx;
    } else if (g->vx > 0 && nx == RIGHT_X && ny >= g->ry && ny < g->ry + PADDLE_H) {
        bounce(g, ny - g->ry);
        nx = g->bx + g->vx;
    }

    if (nx < 0) {
        g->score_r++;
        after_point(g, 1);
    } else if (nx >= PONG_W) {
        g->score_l++;
        after_point(g, -1);
    } else {
        g->bx = nx;
        g->by = ny;
    }

    render(g, frame);
}

void pong_frame_to_panel(const uint8_t frame[PONG_H][PONG_W],
                         uint8_t panel[PANEL_ROWS][PANEL_COLS])
{
    for (int y = 0; y < PONG_H; y++) {
        int n = y % PANEL_ROWS;
        int offset = (y < PANEL_ROWS) ? 0 : 32;
        for (int x = 0; x < PONG_W; x++)
            panel[n][offset + x] = frame[y][x];
    }
}
