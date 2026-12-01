/*
 * Pong core for a 32x32 RGB LED panel (each channel on/off).
 * No platform-specific code in here, so it can go straight onto the hardware build.
 *
 * Colours: uint8_t 0-7 as 0bRGB  (bit2 = Red, bit1 = Green, bit0 = Blue)
 *
 * Output frame: frame[y][x]
 *   [0][0]   = TOP-RIGHT LED
 *   [31][31] = BOTTOM-LEFT LED
 *   y counts down from the top, x counts from the right edge towards the left.
 *
 * Wired panel layout (16 rows x 64 LEDs), if needed: pong_frame_to_panel().
 *   panel[n][0..31]  = top-half row n    (index 0 = right edge)
 *   panel[n][32..63] = bottom-half row n (index 32 = right edge), physical row n+16
 */
#ifndef PONG_CORE_H
#define PONG_CORE_H

#include <stdint.h>

#define PONG_W 32
#define PONG_H 32
#define PANEL_ROWS 16
#define PANEL_COLS 64

#define COL_BLACK   0u
#define COL_BLUE    1u
#define COL_GREEN   2u
#define COL_CYAN    3u
#define COL_RED     4u
#define COL_MAGENTA 5u
#define COL_YELLOW  6u
#define COL_WHITE   7u

#define PADDLE_H  6
#define LEFT_X    1
#define RIGHT_X   (PONG_W - 2)
#define WIN_SCORE 9

typedef struct {
    int score_l, score_r;
    int ly, ry;      /* top y of the left / right paddle */
    int bx, by;      /* ball position, x = 0 on the LEFT in game coordinates */
    int vx, vy;      /* ball velocity, each -1, 0 or +1 */
} Pong;

/* Start a new game. seed feeds the random serve direction. */
void pong_init(Pong *g, unsigned seed);

/* Advance one tick. left_dir / right_dir: -1 = up, 0 = stay, +1 = down.
 * Fills `frame` (32x32, layout described above). */
void pong_step(Pong *g, int left_dir, int right_dir,
               uint8_t frame[PONG_H][PONG_W]);

/* Convert a 32x32 output frame into the wired 16x64 layout. */
void pong_frame_to_panel(const uint8_t frame[PONG_H][PONG_W],
                         uint8_t panel[PANEL_ROWS][PANEL_COLS]);

#endif