// Roll number: BSCS26044
#include "draw.h"
#include <cstdio>
#include <cstring>

const int PANEL_X = 340;
const int PANEL_W = 160;

// Red, green, blue of each piece type. Index 0 is the empty cell.
static const int COLOURS[8][3] = {
    { 24, 26, 36 },
    { 0, 200, 220 },     // I cyan
    { 235, 205, 0 },     // O yellow
    { 165, 60, 210 },    // T purple
    { 50, 195, 70 },     // S green
    { 225, 50, 50 },     // Z red
    { 50, 90, 230 },     // J blue
    { 240, 140, 20 }     // L orange
};

// 5x7 font: 7 rows per letter, each row is a 5-bit number (the highest bit is the left pixel).
static const char FONT_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:<>";
static const int FONT[][7] = {
    { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 },   // A
    { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E },   // B
    { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E },   // C
    { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E },   // D
    { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F },   // E
    { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 },   // F
    { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F },   // G
    { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 },   // H
    { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E },   // I
    { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C },   // J
    { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 },   // K
    { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F },   // L
    { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 },   // M
    { 0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11 },   // N
    { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E },   // O
    { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 },   // P
    { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D },   // Q
    { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 },   // R
    { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E },   // S
    { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 },   // T
    { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E },   // U
    { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 },   // V
    { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A },   // W
    { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 },   // X
    { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 },   // Y
    { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F },   // Z
    { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E },   // 0
    { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E },   // 1
    { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F },   // 2
    { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E },   // 3
    { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 },   // 4
    { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },   // 5
    { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E },   // 6
    { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },   // 7
    { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E },   // 8
    { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C },   // 9
    { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 },   // :
    { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 },   // <
    { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 }    // >
};

void draw_rect(Picture& img, int x, int y, int w, int h, int r, int g, int b) {
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            if (px >= 0 && px < img.W && py >= 0 && py < img.H) {
                img.pic[py][px][0] = r;
                img.pic[py][px][1] = g;
                img.pic[py][px][2] = b;
            }
        }
    }
}

void draw_text(Picture& img, int x, int y, const char text[], int scale, int r, int g, int b) {
    for (int i = 0; text[i] != '\0'; i++) {
        char c = text[i];
        if (c >= 'a' && c <= 'z') {
            c = c - 'a' + 'A';
        }
        for (int k = 0; FONT_CHARS[k] != '\0'; k++) {
            if (FONT_CHARS[k] != c) {
                continue;
            }
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if ((FONT[k][row] >> (4 - col)) & 1) {
                        draw_rect(img, x + (i * 6 + col) * scale, y + row * scale, scale, scale, r, g, b);
                    }
                }
            }
        }
    }
}

static void draw_centred(Picture& img, int centre_x, int y, const char text[], int scale, int r, int g, int b) {
    int width = ((int)strlen(text) * 6 - 1) * scale;
    draw_text(img, centre_x - width / 2, y, text, scale, r, g, b);
}

static void draw_number(Picture& img, int x, int y, int number, int scale) {
    char text[20];
    snprintf(text, sizeof(text), "%d", number);
    draw_text(img, x, y, text, scale, 255, 255, 255);
}

// The first pixel row and column of a cell stay free: they are the grid lines.
static void draw_block(Picture& img, int x, int y, int type) {
    int r = COLOURS[type][0];
    int g = COLOURS[type][1];
    int b = COLOURS[type][2];
    int size = CELL - 1;
    int edge = 3;
    x++;
    y++;
    draw_rect(img, x, y, size, size, r * 6 / 10, g * 6 / 10, b * 6 / 10);
    draw_rect(img, x, y, size - edge, size - edge, (r + 255) / 2, (g + 255) / 2, (b + 255) / 2);
    draw_rect(img, x + edge, y + edge, size - 2 * edge, size - 2 * edge, r, g, b);
}

static void draw_board(Picture& img, const Game& g) {
    draw_rect(img, BOARD_X - 3, BOARD_Y - 3, COLS * CELL + 7, ROWS * CELL + 7, 130, 135, 160);
    draw_rect(img, BOARD_X, BOARD_Y, COLS * CELL + 1, ROWS * CELL + 1, 52, 56, 74);
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            int x = BOARD_X + col * CELL;
            int y = BOARD_Y + row * CELL;
            if (g.board[row][col] == EMPTY) {
                draw_rect(img, x + 1, y + 1, CELL - 1, CELL - 1, COLOURS[0][0], COLOURS[0][1], COLOURS[0][2]);
            } else {
                draw_block(img, x, y, g.board[row][col]);
            }
        }
    }
}

// Draws p with its shape[0][0] in the given board row, solid or only as an outline.
static void draw_piece(Picture& img, const Piece& p, int piece_row, bool outline) {
    for (int i = 0; i < p.size; i++) {
        for (int j = 0; j < p.size; j++) {
            int row = piece_row + i;
            if (p.shape[i][j] == 0 || row < 0) {
                continue;
            }
            int x = BOARD_X + (p.col + j) * CELL;
            int y = BOARD_Y + row * CELL;
            if (outline) {
                const int* c = COLOURS[p.type];
                draw_rect(img, x + 2, y + 2, CELL - 3, CELL - 3, c[0], c[1], c[2]);
                draw_rect(img, x + 4, y + 4, CELL - 7, CELL - 7, COLOURS[0][0], COLOURS[0][1], COLOURS[0][2]);
            } else {
                draw_block(img, x, y, p.type);
            }
        }
    }
}

static void draw_controls(Picture& img, int x, int y) {
    const char* keys[7] = { "< >", "UP", "DOWN", "SPACE", "P", "R", "Q" };
    const char* actions[7] = { "MOVE", "ROTATE", "FASTER", "DROP", "PAUSE", "RESTART", "QUIT" };
    for (int i = 0; i < 7; i++) {
        draw_text(img, x, y + i * 28, keys[i], 2, 255, 255, 255);
        draw_text(img, x + 74, y + i * 28, actions[i], 2, 150, 156, 180);
    }
}

static void draw_next(Picture& img, const Piece& p, int box_x, int box_y, int box_w, int box_h) {
    draw_rect(img, box_x, box_y, box_w, box_h, 130, 135, 160);
    draw_rect(img, box_x + 2, box_y + 2, box_w - 4, box_h - 4, COLOURS[0][0], COLOURS[0][1], COLOURS[0][2]);

    // Centre the filled cells, not the whole shape array, which has empty rows.
    int top = 4, bottom = -1, left = 4, right = -1;
    for (int i = 0; i < p.size; i++) {
        for (int j = 0; j < p.size; j++) {
            if (p.shape[i][j] != 0) {
                if (i < top) top = i;
                if (i > bottom) bottom = i;
                if (j < left) left = j;
                if (j > right) right = j;
            }
        }
    }
    int x = box_x + (box_w - (right - left + 1) * CELL) / 2;
    int y = box_y + (box_h - (bottom - top + 1) * CELL) / 2;
    for (int i = 0; i < p.size; i++) {
        for (int j = 0; j < p.size; j++) {
            if (p.shape[i][j] != 0) {
                draw_block(img, x + (j - left) * CELL, y + (i - top) * CELL, p.type);
            }
        }
    }
}

static void draw_panel(Picture& img, const Game& g) {
    draw_text(img, PANEL_X, 20, "SCORE", 2, 150, 156, 180);
    draw_number(img, PANEL_X, 40, g.score, 3);
    draw_text(img, PANEL_X, 82, "BEST", 2, 150, 156, 180);
    draw_number(img, PANEL_X, 102, g.best, 3);
    draw_text(img, PANEL_X, 144, "LINES", 2, 150, 156, 180);
    draw_number(img, PANEL_X, 164, g.lines, 3);
    draw_text(img, PANEL_X, 206, "LEVEL", 2, 150, 156, 180);
    draw_number(img, PANEL_X, 226, g.level, 3);
    draw_text(img, PANEL_X, 268, "NEXT", 2, 150, 156, 180);
    draw_next(img, g.next, PANEL_X, 290, PANEL_W, 100);
    draw_text(img, PANEL_X, 410, "CONTROLS", 2, 240, 200, 60);
    draw_controls(img, PANEL_X, 438);
}

static void draw_menu(Picture& img) {
    const char title[] = "TETRIS";
    const int title_colours[6] = { PIECE_Z, PIECE_L, PIECE_O, PIECE_S, PIECE_I, PIECE_T };
    int scale = 11;
    int x = (WINDOW_W - (6 * 6 - 1) * scale) / 2;
    for (int i = 0; i < 6; i++) {
        char letter[2] = { title[i], '\0' };
        const int* c = COLOURS[title_colours[i]];
        draw_text(img, x + i * 6 * scale, 100, letter, scale, c[0], c[1], c[2]);
    }
    draw_centred(img, WINDOW_W / 2, 240, "PRESS ENTER TO START", 3, 255, 255, 255);
    draw_controls(img, (WINDOW_W - PANEL_W) / 2, 340);
}

static void draw_message(Picture& img, const Game& g) {
    int centre = BOARD_X + COLS * CELL / 2;
    int x = BOARD_X + 15;
    int w = COLS * CELL - 30;
    int y = 220;
    int h = 170;
    draw_rect(img, x, y, w, h, 255, 255, 255);
    draw_rect(img, x + 3, y + 3, w - 6, h - 6, 14, 15, 22);
    if (g.state == PAUSED) {
        draw_centred(img, centre, y + 30, "PAUSED", 5, 240, 200, 60);
        draw_centred(img, centre, y + 95, "P OR ESC: RESUME", 2, 255, 255, 255);
        draw_centred(img, centre, y + 125, "R: RESTART", 2, 255, 255, 255);
    } else {
        char text[30];
        snprintf(text, sizeof(text), "%d", g.score);
        draw_centred(img, centre, y + 20, "GAME OVER", 4, 235, 70, 70);
        draw_centred(img, centre, y + 65, "FINAL SCORE", 2, 150, 156, 180);
        draw_centred(img, centre, y + 88, text, 4, 255, 255, 255);
        draw_centred(img, centre, y + 135, "ENTER OR R: RESTART", 2, 255, 255, 255);
    }
}

void draw_game(Picture& img, const Game& g) {
    img.W = WINDOW_W;
    img.H = WINDOW_H;
    draw_rect(img, 0, 0, WINDOW_W, WINDOW_H, 14, 15, 22);

    // In the menu there is no current or next piece yet.
    if (g.state == MENU) {
        draw_menu(img);
        return;
    }

    draw_board(img, g);
    if (g.state != GAME_OVER) {
        draw_piece(img, g.current, ghost_row(g), true);
    }
    draw_piece(img, g.current, g.current.row, false);
    draw_panel(img, g);
    if (g.state != PLAYING) {
        draw_message(img, g);
    }
}
