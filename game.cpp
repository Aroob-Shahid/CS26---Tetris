// Roll number: BSCS26044
#include "game.h"
#include <cstdlib>
#include <fstream>
using namespace std;

// Indexed by piece type. Index 0 is EMPTY, so it is never used.
static const int SHAPES[8][4][4] = {
    { {0,0,0,0}, {0,0,0,0}, {0,0,0,0}, {0,0,0,0} },
    { {0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0} },   // I
    { {1,1,0,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0} },   // O
    { {0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} },   // T
    { {0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0} },   // S
    { {1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} },   // Z
    { {1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} },   // J
    { {0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }    // L
};

Piece make_piece(int type) {
    Piece p;
    p.type = type;
    p.size = 3;
    if (type == PIECE_I) p.size = 4;
    if (type == PIECE_O) p.size = 2;

    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            p.shape[r][c] = SHAPES[type][r][c];

    p.row = 0;
    if (type == PIECE_I) p.row = -1;    // the top row of its box is empty
    p.col = (COLS - p.size) / 2;
    return p;
}

bool fits(const Game& g, const Piece& p) {
    for (int r = 0; r < p.size; r++) {
        for (int c = 0; c < p.size; c++) {
            if (p.shape[r][c] == 0) continue;
            int row = p.row + r;
            int col = p.col + c;
            if (col < 0 || col >= COLS || row >= ROWS) return false;
            if (row >= 0 && g.board[row][col] != EMPTY) return false;
        }
    }
    return true;
}

static void fill_bag(Game& g) {
    for (int i = 0; i < 7; i++)
        g.bag[i] = i + 1;

    // Fisher-Yates shuffle: every order is equally likely.
    for (int i = 6; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = g.bag[i];
        g.bag[i] = g.bag[j];
        g.bag[j] = temp;
    }
    g.bag_used = 0;
}

static Piece take_from_bag(Game& g) {
    if (g.bag_used == 7) fill_bag(g);
    int type = g.bag[g.bag_used];
    g.bag_used++;
    return make_piece(type);
}

void start_game(Game& g, double now) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            g.board[r][c] = EMPTY;

    fill_bag(g);
    g.current = take_from_bag(g);
    g.next = take_from_bag(g);
    g.score = 0;
    g.lines = 0;
    g.level = 1;
    g.last_fall = now;
    g.state = PLAYING;
}

void toggle_pause(Game& g, double now) {
    if (g.state != PLAYING && g.state != PAUSED) return;

    // While paused, last_fall holds the seconds already waited since the last
    // fall. Resuming turns that back into a time, so the same line works both ways.
    g.last_fall = now - g.last_fall;

    if (g.state == PLAYING) g.state = PAUSED;
    else g.state = PLAYING;
}

int clear_lines(Game& g) {
    int count = 0;
    int target = ROWS - 1;      // where the next kept row goes

    for (int r = ROWS - 1; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < COLS; c++)
            if (g.board[r][c] == EMPTY) full = false;

        if (full) {
            count++;
        } else {
            for (int c = 0; c < COLS; c++)
                g.board[target][c] = g.board[r][c];
            target--;
        }
    }

    for (int r = target; r >= 0; r--)
        for (int c = 0; c < COLS; c++)
            g.board[r][c] = EMPTY;

    return count;
}

int line_score(int count, int level) {
    if (count == 1) return 40 * level;
    if (count == 2) return 100 * level;
    if (count == 3) return 300 * level;
    if (count == 4) return 1200 * level;
    return 0;
}

double fall_delay(int level) {
    double delay = 0.8 - 0.07 * (level - 1);
    if (delay < 0.1) delay = 0.1;
    return delay;
}

static void lock_piece(Game& g, double now) {
    bool above_top = false;
    for (int r = 0; r < g.current.size; r++) {
        for (int c = 0; c < g.current.size; c++) {
            if (g.current.shape[r][c] == 0) continue;
            int row = g.current.row + r;
            int col = g.current.col + c;
            if (row < 0) above_top = true;
            else g.board[row][col] = g.current.type;
        }
    }
    if (above_top) {
        g.state = GAME_OVER;
        return;
    }

    int count = clear_lines(g);
    g.score += line_score(count, g.level);      // uses the level before it goes up
    g.lines += count;
    g.level = g.lines / 10 + 1;

    g.current = g.next;
    g.next = take_from_bag(g);
    g.last_fall = now;
    if (!fits(g, g.current)) g.state = GAME_OVER;
}

// Moves the current piece only if the new place is free.
static bool try_move(Game& g, int drow, int dcol) {
    Piece moved = g.current;
    moved.row += drow;
    moved.col += dcol;
    if (!fits(g, moved)) return false;
    g.current = moved;
    return true;
}

bool move_piece(Game& g, int dcol) {
    if (g.state != PLAYING) return false;
    return try_move(g, 0, dcol);
}

bool rotate_piece(Game& g) {
    if (g.state != PLAYING) return false;

    Piece turned = g.current;
    int size = turned.size;
    for (int r = 0; r < size; r++)
        for (int c = 0; c < size; c++)
            turned.shape[r][c] = g.current.shape[size - 1 - c][r];

    const int shifts[5] = { 0, -1, 1, -2, 2 };
    for (int i = 0; i < 5; i++) {
        turned.col = g.current.col + shifts[i];
        if (fits(g, turned)) {
            g.current = turned;
            return true;
        }
    }
    return false;
}

bool soft_drop(Game& g, double now) {
    if (g.state != PLAYING) return false;
    if (!try_move(g, 1, 0)) return false;
    g.score += 1;
    g.last_fall = now;
    return true;
}

int ghost_row(const Game& g) {
    Piece p = g.current;
    p.row++;
    while (fits(g, p))
        p.row++;
    return p.row - 1;
}

void hard_drop(Game& g, double now) {
    if (g.state != PLAYING) return;
    int row = ghost_row(g);
    g.score += 2 * (row - g.current.row);
    g.current.row = row;
    lock_piece(g, now);
}

void update(Game& g, double now) {
    if (g.state != PLAYING) return;
    if (now - g.last_fall < fall_delay(g.level)) return;

    // Only one row per call, so a frozen window does not make the piece jump.
    if (!try_move(g, 1, 0)) lock_piece(g, now);
    g.last_fall = now;
}

int load_best(const char filename[]) {
    ifstream file(filename);
    int best;
    if (!(file >> best) || best < 0) return 0;
    return best;
}

bool save_best(const char filename[], int best) {
    ofstream file(filename);
    file << best << endl;
    return file.good();
}
