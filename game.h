// Roll number: BSCS26044
#ifndef GAME_H
#define GAME_H

// The rules of Tetris. Nothing in here draws or reads the keyboard,
// so tests.cpp can check the rules without opening a window.

const int ROWS = 20;
const int COLS = 10;

// Piece types. The board stores the same numbers, 0 means an empty cell.
const int EMPTY = 0;
const int PIECE_I = 1;
const int PIECE_O = 2;
const int PIECE_T = 3;
const int PIECE_S = 4;
const int PIECE_Z = 5;
const int PIECE_J = 6;
const int PIECE_L = 7;

enum State { MENU, PLAYING, PAUSED, GAME_OVER };

struct Piece {
    int type;           // PIECE_I .. PIECE_L
    int size;           // the shape uses the top-left size x size cells: I = 4, O = 2, others = 3
    int shape[4][4];    // 1 = filled, 0 = empty
    int row;            // board row of shape[0][0], can be negative
    int col;            // board column of shape[0][0], can be negative
};

struct Game {
    int board[ROWS][COLS];
    Piece current;
    Piece next;
    int bag[7];         // the 7 types in random order, so every piece comes once per 7
    int bag_used;       // how many of the bag were already taken
    int score;
    int lines;
    int level;          // starts at 1, goes up every 10 lines
    int best = 0;       // highest score so far, start_game keeps it
    double last_fall;   // time of the last gravity step
    State state;
};

Piece make_piece(int type);                 // unrotated piece at its spawn position
bool fits(const Game& g, const Piece& p);   // false if p hits a side, the floor or a locked cell; above the top is allowed

void start_game(Game& g, double now);       // empty board, score 0, state PLAYING
void toggle_pause(Game& g, double now);     // PLAYING <-> PAUSED, does nothing in other states

// These do nothing (and return false) unless the state is PLAYING.
bool move_piece(Game& g, int dcol);         // -1 = left, +1 = right
bool rotate_piece(Game& g);                 // clockwise, shifts sideways if a wall is in the way
bool soft_drop(Game& g, double now);        // one row down for 1 point; false if it could not move (never locks)
void hard_drop(Game& g, double now);        // drops and locks at once, 2 points per row
void update(Game& g, double now);           // gravity: call once per frame

int ghost_row(const Game& g);               // value of current.row if it dropped straight down
int clear_lines(Game& g);                   // removes full rows, returns how many (no scoring)
int line_score(int count, int level);       // 40, 100, 300, 1200 for 1 to 4 lines, times level
double fall_delay(int level);               // seconds per row

int load_best(const char filename[]);               // 0 if the file is missing or damaged
bool save_best(const char filename[], int best);    // false if the file could not be written

#endif
