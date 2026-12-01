"""
Pong for a 32x32 RGB LED panel wired as 16 rows x 64 LEDs.

Each game tick, Pong.step() returns a 32 x 32 array of 3-bit colour values,
laid out like the physical panel: frame[y][x], where [0][0] is the TOP-RIGHT
LED and [31][31] is the BOTTOM-LEFT LED (y counts down from the top, x counts
from the right edge towards the left).

If you still need the wired 16 x 64 layout, pass the frame through
logical_to_panel() (see below).

Colour format: each pixel is an int 0-7 where each channel is simply on/off:
  bit 2 (value 4) = Red, bit 1 (value 2) = Green, bit 0 (value 1) = Blue
  e.g. 0b100 = red, 0b011 = cyan, 0b111 = white, 0b000 = off.
If your lab partner's bit order differs, just change the constants below.

Panel layout assumed (from the wiring diagram):
  panel[n][0..31]  = top-half row n.     Index 0 = LED 1  = RIGHT edge,
                                         index 31 = LED 32 = LEFT edge.
  panel[n][32..63] = bottom-half row n.  Index 32 = LED 33 = RIGHT edge,
                                         index 63 = LED 64 = LEFT edge.
  Row n of the bottom half is physical row (n + 16) from the top.

If the real wiring differs, ONLY logical_to_panel() needs changing.
"""

import curses
import random
import time

W = 32
H = 32
PANEL_ROWS = 16
PANEL_COLS = 64

# 3-bit colours: 0bRGB
BLACK = 0b000
BLUE = 0b001
GREEN = 0b010
CYAN = 0b011
RED = 0b100
MAGENTA = 0b101
YELLOW = 0b110
WHITE = 0b111

PADDLE_H = 6
LEFT_X = 1
RIGHT_X = W - 2
WIN_SCORE = 9
TICK_SECONDS = 0.07   # game speed: the ball moves 1 LED per tick

# 3x5 digit font, each digit = 5 rows of 3 bits
DIGITS = [
    [0b111, 0b101, 0b101, 0b101, 0b111],  # 0
    [0b010, 0b110, 0b010, 0b010, 0b111],  # 1
    [0b111, 0b001, 0b111, 0b100, 0b111],  # 2
    [0b111, 0b001, 0b111, 0b001, 0b111],  # 3
    [0b101, 0b101, 0b111, 0b001, 0b001],  # 4
    [0b111, 0b100, 0b111, 0b001, 0b111],  # 5
    [0b111, 0b100, 0b111, 0b101, 0b111],  # 6
    [0b111, 0b001, 0b001, 0b001, 0b001],  # 7
    [0b111, 0b101, 0b111, 0b101, 0b111],  # 8
    [0b111, 0b101, 0b111, 0b001, 0b111],  # 9
]


def new_frame():
    """A blank 32x32 frame."""
    return [[BLACK for _ in range(W)] for _ in range(H)]


def mirror(frame):
    """Flip a frame left <-> right. The game is drawn with x = 0 on the left;
    the output array has x = 0 on the right, so step() mirrors before returning."""
    return [row[::-1] for row in frame]


def logical_to_panel(frame):
    """Convert the 32x32 output frame (x = 0 at the right edge) into the wired
    16x64 layout. Since index 0 of each half-row is also the right edge, this is a
    straight copy: top half -> indices 0-31, bottom half -> indices 32-63."""
    panel = [[BLACK for _ in range(PANEL_COLS)] for _ in range(PANEL_ROWS)]
    for y in range(H):
        n = y % PANEL_ROWS
        offset = 0 if y < PANEL_ROWS else 32
        for x in range(W):
            panel[n][offset + x] = frame[y][x]
    return panel


def panel_to_logical(panel):
    """Inverse of logical_to_panel()."""
    f = new_frame()
    for y in range(H):
        n = y % PANEL_ROWS
        offset = 0 if y < PANEL_ROWS else 32
        for x in range(W):
            f[y][x] = panel[n][offset + x]
    return f


class Pong:
    def __init__(self):
        self.score_l = 0
        self.score_r = 0
        self.ly = (H - PADDLE_H) // 2   # top y of left paddle
        self.ry = (H - PADDLE_H) // 2   # top y of right paddle
        self.serve(random.choice([-1, 1]))

    def serve(self, direction):
        """Put ball in the centre, heading in `direction` (-1 left, +1 right)."""
        self.bx = W // 2
        self.by = H // 2
        self.vx = direction
        self.vy = random.choice([-1, 0, 1])

    def step(self, left_dir=0, right_dir=0):
        """
        Advance the game one tick.
        left_dir / right_dir: -1 = move up, 0 = stay, 1 = move down.
        Returns the 32x32 frame: frame[y][x] = 3-bit colour,
        [0][0] = top-right LED, [31][31] = bottom-left LED.
        """
        # Move paddles (clamped to the screen)
        self.ly = max(0, min(H - PADDLE_H, self.ly + left_dir))
        self.ry = max(0, min(H - PADDLE_H, self.ry + right_dir))

        # Move ball vertically, bouncing off top/bottom
        ny = self.by + self.vy
        if ny < 0 or ny >= H:
            self.vy = -self.vy
            ny = self.by + self.vy
        nx = self.bx + self.vx

        # Paddle collisions
        if self.vx < 0 and nx == LEFT_X and self.ly <= ny < self.ly + PADDLE_H:
            self._bounce(ny - self.ly)
            nx = self.bx + self.vx
        elif self.vx > 0 and nx == RIGHT_X and self.ry <= ny < self.ry + PADDLE_H:
            self._bounce(ny - self.ry)
            nx = self.bx + self.vx

        # Scoring
        if nx < 0:
            self.score_r += 1
            self._after_point(1)
        elif nx >= W:
            self.score_l += 1
            self._after_point(-1)
        else:
            self.bx, self.by = nx, ny

        return mirror(self.render())

    def _bounce(self, hit_offset):
        """Reverse x; top third of paddle sends ball up, bottom third down."""
        self.vx = -self.vx
        if hit_offset < PADDLE_H // 3:
            self.vy = -1
        elif hit_offset >= PADDLE_H - PADDLE_H // 3:
            self.vy = 1
        # middle third keeps the current vy

    def _after_point(self, serve_dir):
        if self.score_l >= WIN_SCORE or self.score_r >= WIN_SCORE:
            self.score_l = self.score_r = 0
        self.serve(serve_dir)

    def render(self):
        """Draw the current game state into a 32x32 frame with x = 0 on the LEFT
        (internal only; step() mirrors it for output)."""
        f = new_frame()

        for y in range(0, H, 2):           # dotted centre line
            f[y][W // 2] = GREEN

        self._draw_digit(f, self.score_l, 12, 1, BLUE)
        self._draw_digit(f, self.score_r, 17, 1, RED)

        for i in range(PADDLE_H):
            f[self.ly + i][LEFT_X] = BLUE
            f[self.ry + i][RIGHT_X] = RED

        f[self.by][self.bx] = WHITE
        return f

    @staticmethod
    def _draw_digit(f, d, x0, y0, colour):
        for row in range(5):
            for col in range(3):
                if DIGITS[d][row] & (0b100 >> col):
                    f[y0 + row][x0 + col] = colour


def read_directions(stdscr):
    """Drain every key pressed since the last tick and return (left_dir, right_dir).
    Terminals can't report key-release, so each key PRESS nudges the paddle one LED.
    Returns None if the player pressed Q."""
    left = right = 0
    while True:
        k = stdscr.getch()
        if k == -1:
            break
        if k in (ord("q"), ord("Q")):
            return None
        if k in (ord("w"), ord("W")):
            left -= 1
        elif k in (ord("s"), ord("S")):
            left += 1
        elif k in (curses.KEY_UP, ord("i"), ord("I")):
            right -= 1
        elif k in (curses.KEY_DOWN, ord("k"), ord("K")):
            right += 1
    return max(-1, min(1, left)), max(-1, min(1, right))


def draw(stdscr, frame):
    """Draw the 32x32 output frame as it looks on the panel (un-mirrored for the screen).
    Each terminal character shows TWO vertically stacked LEDs using the half-block
    character (top LED = foreground colour, bottom LED = background colour), so the
    32x32 picture only needs 16 terminal rows and 32 columns."""
    f = mirror(frame)
    for ty in range(H // 2):
        for x in range(W):
            top, bottom = f[2 * ty][x], f[2 * ty + 1][x]
            stdscr.addstr(ty, x, "\u2580", curses.color_pair(top * 8 + bottom + 1))
    stdscr.addstr(H // 2, 0, "Left: W/S   Right: Up/Down or I/K   Q: quit")
    stdscr.refresh()


def main(stdscr):
    curses.curs_set(0)
    stdscr.nodelay(True)
    stdscr.keypad(True)
    curses.start_color()
    # our 3-bit colours are 0bRGB; curses wants 0bBGR, so convert
    def to_curses(c):
        return ((c >> 2) & 1) | (((c >> 1) & 1) << 1) | ((c & 1) << 2)

    # one colour pair per (top LED colour, bottom LED colour) combination
    for top in range(8):
        for bottom in range(8):
            curses.init_pair(top * 8 + bottom + 1, to_curses(top), to_curses(bottom))

    rows, cols = stdscr.getmaxyx()
    if rows < H // 2 + 1 or cols < W + 1:
        raise SystemExit(f"Terminal too small: need {W + 1}x{H // 2 + 1}, have {cols}x{rows}")

    game = Pong()
    while True:
        t0 = time.time()
        dirs = read_directions(stdscr)
        if dirs is None:
            break
        frame = game.step(*dirs)        # <- this 32x32 array goes to the LED driver
        draw(stdscr, frame)
        time.sleep(max(0, TICK_SECONDS - (time.time() - t0)))


if __name__ == "__main__":
    curses.wrapper(main)