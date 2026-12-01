/*
 * Two-player terminal demo for the Pong core.
 *   Left player (blue):  W / S
 *   Right player (red):  Up / Down arrows, or I / K
 *   Q: quit
 * Each key PRESS moves a paddle one LED (terminals don't report key release).
 *
 * In the real project, replace draw() and read_directions() with the LED driver
 * and the real inputs; the frame from pong_step() is what your lab partner's
 * function consumes.
 *
 * Build:  gcc -O2 -Wall -o pong main.c pong.c        (Linux / macOS / MinGW)
 *         cl main.c pong.c                           (MSVC)
 */
#include "pong.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define TICK_MS 70

#ifdef _WIN32
#include <windows.h>
#include <conio.h>

static void term_init(void)
{
    SetConsoleOutputCP(CP_UTF8);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode | 0x0004); /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
}
static void term_restore(void) {}
static void sleep_ms(int ms) { Sleep(ms); }

/* returns 0 on quit */
static int read_directions(int *left, int *right)
{
    *left = *right = 0;
    while (_kbhit()) {
        int k = _getch();
        if (k == 0 || k == 224) {          /* arrow keys: prefix + code */
            k = _getch();
            if (k == 72) (*right)--;       /* up */
            else if (k == 80) (*right)++;  /* down */
        } else if (k == 'q' || k == 'Q') {
            return 0;
        } else if (k == 'w' || k == 'W') (*left)--;
        else if (k == 's' || k == 'S') (*left)++;
        else if (k == 'i' || k == 'I') (*right)--;
        else if (k == 'k' || k == 'K') (*right)++;
    }
    return 1;
}
#else
#include <termios.h>
#include <unistd.h>

static struct termios saved_tio;

static void term_restore(void)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &saved_tio);
    printf("\x1b[0m\x1b[?25h\n");
    fflush(stdout);
}
static void term_init(void)
{
    tcgetattr(STDIN_FILENO, &saved_tio);
    struct termios raw = saved_tio;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;   /* non-blocking reads */
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    atexit(term_restore);
}
static void sleep_ms(int ms)
{
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

static int read_directions(int *left, int *right)
{
    unsigned char buf[256];
    *left = *right = 0;
    ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
    for (ssize_t i = 0; i < n; i++) {
        unsigned char k = buf[i];
        if (k == 0x1b && i + 2 < n && buf[i + 1] == '[') {   /* arrow keys */
            if (buf[i + 2] == 'A') (*right)--;
            else if (buf[i + 2] == 'B') (*right)++;
            i += 2;
        } else if (k == 'q' || k == 'Q') {
            return 0;
        } else if (k == 'w' || k == 'W') (*left)--;
        else if (k == 's' || k == 'S') (*left)++;
        else if (k == 'i' || k == 'I') (*right)--;
        else if (k == 'k' || k == 'K') (*right)++;
    }
    return 1;
}
#endif

static int clamp1(int v) { return v < -1 ? -1 : (v > 1 ? 1 : v); }

/* ANSI colour index (0bBGR) from our 0bRGB */
static int ansi(uint8_t c)
{
    return ((c >> 2) & 1) | (((c >> 1) & 1) << 1) | ((c & 1) << 2);
}

/* Draw the 32x32 output frame the way it looks on the panel. Two LEDs per
 * character using the half-block glyph (top = foreground, bottom = background),
 * so it needs only 32 columns x 17 rows. */
static void draw(uint8_t frame[PONG_H][PONG_W])
{
    printf("\x1b[H");
    for (int ty = 0; ty < PONG_H / 2; ty++) {
        for (int sx = 0; sx < PONG_W; sx++) {
            int x = PONG_W - 1 - sx;   /* frame x = 0 is the right edge */
            int top = ansi(frame[2 * ty][x]);
            int bot = ansi(frame[2 * ty + 1][x]);
            printf("\x1b[%d;%dm\xE2\x96\x80", 30 + top, 40 + bot);
        }
        printf("\x1b[0m\n");
    }
    printf("Left: W/S   Right: Up/Down or I/K   Q: quit\n");
    fflush(stdout);
}

int main(void)
{
    static uint8_t frame[PONG_H][PONG_W];
    Pong game;

    term_init();
    printf("\x1b[2J\x1b[?25l");
    pong_init(&game, (unsigned)time(NULL));

    for (;;) {
        int l, r;
        if (!read_directions(&l, &r))
            break;
        pong_step(&game, clamp1(l), clamp1(r), frame);  /* <- frame goes to the LED driver */
        draw(frame);
        sleep_ms(TICK_MS);
    }

#ifdef _WIN32
    printf("\x1b[0m\x1b[?25h\n");
#endif
    term_restore();
    return 0;
}
