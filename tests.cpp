// Roll number: BSCS26044
// Build and run
// g++ tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
// ./tetris_app.exe
#include <iostream>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <fstream>
#include "game.h"
#include "draw.h"
using namespace std;

int passed = 0;
int failed = 0;

// Global because a Picture is 3 MB, too big for the stack.
Picture img;
Picture img2;

void check(bool ok, const char name[]) {
    if (ok) {
        passed++;
    } else {
        failed++;
        cout << "FAILED: " << name << endl;
    }
}

// ---------- helpers ----------

bool same_shape(const Piece& a, const Piece& b) {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (a.shape[r][c] != b.shape[r][c]) return false;
    return true;
}

bool same_piece(const Piece& a, const Piece& b) {
    return a.type == b.type && a.size == b.size && a.row == b.row && a.col == b.col && same_shape(a, b);
}

bool same_board(const Game& a, const Game& b) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (a.board[r][c] != b.board[r][c]) return false;
    return true;
}

bool same_game(const Game& a, const Game& b) {
    for (int i = 0; i < 7; i++)
        if (a.bag[i] != b.bag[i]) return false;
    return same_board(a, b) && same_piece(a.current, b.current) && same_piece(a.next, b.next)
        && a.bag_used == b.bag_used && a.score == b.score && a.lines == b.lines
        && a.level == b.level && a.best == b.best && a.last_fall == b.last_fall && a.state == b.state;
}

// The rotation rule, written again here so the game's own version is checked.
Piece turned(const Piece& p) {
    Piece t = p;
    for (int r = 0; r < p.size; r++)
        for (int c = 0; c < p.size; c++)
            t.shape[r][c] = p.shape[p.size - 1 - c][r];
    return t;
}

Piece make_turned(int type, int turns, int row, int col) {
    Piece p = make_piece(type);
    for (int i = 0; i < turns; i++) p = turned(p);
    p.row = row;
    p.col = col;
    return p;
}

// The fits rule, written again here.
bool should_fit(const Game& g, const Piece& p) {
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

int count_cells(const Game& g) {
    int n = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (g.board[r][c] != EMPTY) n++;
    return n;
}

bool row_full(const Game& g, int r) {
    for (int c = 0; c < COLS; c++)
        if (g.board[r][c] == EMPTY) return false;
    return true;
}

bool board_empty(const Game& g) {
    return count_cells(g) == 0;
}

void clear_board(Game& g) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            g.board[r][c] = EMPTY;
}

// Fills a row except one column. Use hole = -1 for a full row.
void fill_row(Game& g, int r, int hole) {
    for (int c = 0; c < COLS; c++)
        g.board[r][c] = (c == hole) ? EMPTY : 1 + (r + c) % 7;
}

// ---------- rules ----------

void test_shapes() {
    // The rows of each shape, in the order I O T S Z J L.
    const char* wanted[7][4] = {
        {"0000", "1111", "0000", "0000"},
        {"1100", "1100", "0000", "0000"},
        {"0100", "1110", "0000", "0000"},
        {"0110", "1100", "0000", "0000"},
        {"1100", "0110", "0000", "0000"},
        {"1000", "1110", "0000", "0000"},
        {"0010", "1110", "0000", "0000"}
    };
    int sizes[7] = {4, 2, 3, 3, 3, 3, 3};
    for (int type = 1; type <= 7; type++) {
        Piece p = make_piece(type);
        bool ok = true;
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++)
                if (p.shape[r][c] != wanted[type - 1][r][c] - '0') ok = false;
        check(ok, "spawn shape");
        check(p.type == type, "piece remembers its type");
        check(p.size == sizes[type - 1], "piece size");
        check(p.col == (COLS - p.size) / 2, "spawn column");
        check(p.row == (type == PIECE_I ? -1 : 0), "spawn row");
    }
}

void test_fits() {
    Game g;
    start_game(g, 0);
    Piece o = make_piece(PIECE_O);
    check(fits(g, o), "spawn position fits on an empty board");
    o.col = 0;
    check(fits(g, o), "touching the left side fits");
    o.col = -1;
    check(!fits(g, o), "past the left side does not fit");
    o.col = COLS - 2;
    check(fits(g, o), "touching the right side fits");
    o.col = COLS - 1;
    check(!fits(g, o), "past the right side does not fit");
    o.col = 4;
    o.row = ROWS - 2;
    check(fits(g, o), "standing on the floor fits");
    o.row = ROWS - 1;
    check(!fits(g, o), "through the floor does not fit");
    o.row = -1;
    check(fits(g, o), "half above the top fits");
    o.row = -10;
    check(fits(g, o), "fully above the top fits");
    o.col = -1;
    check(!fits(g, o), "above the top but past the side does not fit");

    Piece i = make_turned(PIECE_I, 1, 5, -2);
    check(fits(g, i), "empty columns of the box may be outside");

    g.board[10][4] = PIECE_T;
    o.col = 4;
    o.row = 8;
    check(fits(g, o), "standing on a locked cell fits");
    o.row = 9;
    check(!fits(g, o), "a locked cell blocks");
    Piece t = make_piece(PIECE_T);
    t.row = 10;
    t.col = 4;
    check(fits(g, t), "the empty corner of a T may overlap a locked cell");

    // Random boards and positions against the same rule written above.
    bool ok = true;
    for (int n = 0; n < 5000; n++) {
        clear_board(g);
        for (int k = 0; k < 40; k++) g.board[rand() % ROWS][rand() % COLS] = 1 + rand() % 7;
        Piece p = make_turned(1 + rand() % 7, rand() % 4, rand() % 28 - 5, rand() % 18 - 4);
        if (fits(g, p) != should_fit(g, p)) ok = false;
    }
    check(ok, "fits agrees with the rule on random boards");
}

void test_bag() {
    bool all_once = true;
    bool orders_differ = false;
    int first_order[7];
    for (int game = 0; game < 20; game++) {
        Game g;
        start_game(g, 0);
        for (int group = 0; group < 10; group++) {
            int seen[8] = {0};
            for (int i = 0; i < 7; i++) {
                int type = g.current.type;
                if (type < 1 || type > 7) {
                    check(false, "piece type is 1 to 7");
                    return;
                }
                seen[type]++;
                if (group == 0 && game == 0) first_order[i] = type;
                if (group == 0 && game > 0 && first_order[i] != type) orders_differ = true;
                clear_board(g);
                hard_drop(g, 0);
            }
            for (int type = 1; type <= 7; type++)
                if (seen[type] != 1) all_once = false;
        }
    }
    check(all_once, "every 7 pieces contain each type once");
    check(orders_differ, "the piece order is not the same in every game");
}

void test_move() {
    Game g;
    start_game(g, 0);
    g.current = make_piece(PIECE_O);
    Game before = g;
    check(move_piece(g, -1), "move left works");
    before.current.col--;
    check(same_game(g, before), "move left changes only the column");
    check(move_piece(g, 1), "move right works");
    before.current.col++;
    check(same_game(g, before), "move right changes only the column");

    int steps = 0;
    while (steps < 50 && move_piece(g, -1)) steps++;
    check(steps == 4 && g.current.col == 0, "left side stops the piece");
    steps = 0;
    while (steps < 50 && move_piece(g, 1)) steps++;
    check(steps == 8 && g.current.col == 8, "right side stops the piece");

    g.current = make_piece(PIECE_O);
    g.board[1][3] = PIECE_J;
    before = g;
    check(!move_piece(g, -1), "a locked cell stops a sideways move");
    check(same_game(g, before), "a blocked move changes nothing");
}

void test_rotate() {
    Game g;
    start_game(g, 0);
    for (int type = 1; type <= 7; type++) {
        g.current = make_piece(type);
        g.current.row = 8;
        Game before = g;
        bool ok = true;
        for (int i = 0; i < 4; i++) {
            Piece wanted = turned(g.current);
            if (!rotate_piece(g)) ok = false;
            if (!same_piece(g.current, wanted)) ok = false;
        }
        check(ok, "each rotation is one clockwise turn in place");
        check(same_game(g, before), "four rotations change nothing");
    }

    // One turn written by hand: T pointing up becomes T pointing right.
    g.current = make_piece(PIECE_T);
    g.current.row = 8;
    rotate_piece(g);
    check(g.current.shape[1][2] == 1 && g.current.shape[1][0] == 0, "T turns clockwise");

    // Vertical I flat against both sides: the box column that holds it is 2 or 1.
    int turns[4] = {1, 1, 3, 3};
    int cols[4] = {-2, 7, -1, 8};
    int wanted_cols[4] = {0, 6, 0, 6};
    for (int i = 0; i < 4; i++) {
        g.current = make_turned(PIECE_I, turns[i], 8, cols[i]);
        Piece wanted = turned(g.current);
        wanted.col = wanted_cols[i];
        check(rotate_piece(g), "vertical I at a side can rotate");
        check(same_piece(g.current, wanted), "vertical I at a side is shifted by the right amount");
    }

    // An upside-down T at box column 4 needs the square above its middle.
    // Blocking row 8 bit by bit forces each shift in turn: -1, +1, -2, +2, none.
    clear_board(g);
    int block[5] = {5, 4, 6, 3, 7};
    int shift[5] = {-1, 1, -2, 2, 0};
    for (int i = 0; i < 5; i++) {
        g.board[8][block[i]] = PIECE_Z;
        g.current = make_turned(PIECE_T, 2, 8, 4);
        Game before = g;
        Piece wanted = turned(g.current);
        wanted.col = 4 + shift[i];
        bool result = rotate_piece(g);
        if (i < 4) {
            check(result, "rotation finds a free shift");
            check(same_piece(g.current, wanted), "shifts are tried in the order 0 -1 +1 -2 +2");
        } else {
            check(!result, "rotation with no room returns false");
            check(same_game(g, before), "rotation with no room changes nothing");
        }
    }
}

void test_soft_drop() {
    Game g;
    start_game(g, 1.0);
    g.current = make_piece(PIECE_O);
    Game before = g;
    check(soft_drop(g, 1.25), "soft drop moves");
    before.current.row++;
    before.score++;
    before.last_fall = 1.25;
    check(same_game(g, before), "soft drop: one row, 1 point, last_fall = now");

    int moves = 1;
    while (moves < 50 && soft_drop(g, 1.5)) moves++;
    check(moves == ROWS - 2, "soft drop stops on the floor");
    check(g.current.row == ROWS - 2, "piece stands on the floor");
    check(g.score == ROWS - 2, "1 point per row");
    int type = g.current.type;
    check(!soft_drop(g, 2.0), "soft drop at the bottom returns false");
    check(board_empty(g) && g.current.type == type && g.current.row == ROWS - 2, "soft drop never locks");
    check(g.score == ROWS - 2, "no points when it cannot move");
}

void test_hard_drop() {
    for (int type = 1; type <= 7; type++) {
        Game g;
        start_game(g, 0);
        g.current = make_piece(type);
        int next_type = g.next.type;
        Piece landed = g.current;
        int rows = 0;
        while (true) {
            landed.row++;
            if (!should_fit(g, landed)) break;
            rows++;
        }
        landed.row--;
        hard_drop(g, 3.0);

        bool ok = true;
        for (int r = 0; r < landed.size; r++)
            for (int c = 0; c < landed.size; c++)
                if (landed.shape[r][c] == 1 && g.board[landed.row + r][landed.col + c] != type) ok = false;
        check(ok, "locked cells hold the type number");
        check(count_cells(g) == 4, "exactly 4 cells are locked");
        check(g.score == 2 * rows, "hard drop gives 2 points per row");
        check(same_piece(g.current, make_piece(next_type)), "next becomes current at the spawn position");
        check(g.next.type >= 1 && g.next.type <= 7, "there is a new next piece");
        check(g.state == PLAYING, "still playing after a hard drop");
        update(g, 3.0 + fall_delay(1) - 0.01);
        check(same_piece(g.current, make_piece(next_type)), "the new piece waits a full delay before it falls");
    }
}

void test_update() {
    Game g;
    start_game(g, 0);
    g.current = make_piece(PIECE_O);
    Game before = g;
    update(g, fall_delay(1) - 0.01);
    check(same_game(g, before), "no fall before the delay is over");
    update(g, fall_delay(1));
    check(g.current.row == 1, "falls when the delay is over");
    check(g.score == 0, "gravity gives no points");
    update(g, fall_delay(1) + 0.01);
    check(g.current.row == 1, "gravity starts a new delay after each row");
    update(g, 100);
    check(g.current.row == 2, "at most one row per call after a long wait");

    // Level 5 is faster than level 1.
    start_game(g, 0);
    g.current = make_piece(PIECE_O);
    g.level = 5;
    g.lines = 40;
    update(g, fall_delay(5) + 0.001);
    check(g.current.row == 1, "gravity uses the delay of the level");

    start_game(g, 0);
    g.current = make_piece(PIECE_O);
    g.current.row = ROWS - 2;
    int next_type = g.next.type;
    update(g, 0.5);
    check(board_empty(g), "a landed piece does not lock early");
    update(g, 1.0);
    check(count_cells(g) == 4 && g.board[ROWS - 1][4] == PIECE_O && g.board[ROWS - 2][5] == PIECE_O,
          "a landed piece locks where it stands");
    check(same_piece(g.current, make_piece(next_type)), "next piece appears after gravity locks");
    check(g.score == 0, "locking without lines gives no points");
}

void test_line_points() {
    int base[5] = {0, 40, 100, 300, 1200};
    for (int level = 1; level <= 12; level++)
        for (int n = 0; n <= 4; n++)
            check(line_score(n, level) == base[n] * level, "line_score");
    check(line_score(5, 3) == 0, "line_score is 0 for 5 lines");
    check(line_score(-1, 3) == 0, "line_score is 0 for -1 lines");

    for (int level = 1; level <= 40; level++) {
        double wanted = 0.8 - 0.07 * (level - 1);
        if (wanted < 0.1) wanted = 0.1;
        check(fabs(fall_delay(level) - wanted) < 0.000001, "fall_delay");
    }

    // A vertical I in the hole on the right clears n rows. It is placed at the
    // bottom already, so there are no drop points. lines_before is just under a level-up.
    for (int n = 1; n <= 4; n++) {
        for (int by_gravity = 0; by_gravity < 2; by_gravity++) {
            Game g;
            start_game(g, 0);
            g.lines = 19;
            g.level = 2;
            g.score = 1000;
            for (int r = ROWS - n; r < ROWS; r++) fill_row(g, r, 9);
            g.current = make_turned(PIECE_I, 1, ROWS - 4, 7);
            if (by_gravity == 1) update(g, 50);
            else hard_drop(g, 0);
            check(g.score == 1000 + base[n] * 2, "line points use the level before the level-up");
            check(g.lines == 19 + n, "lines are counted");
            check(g.level == 3, "level goes up at 20 lines");
            check(count_cells(g) == 4 - n, "only the rest of the I is left");
            check(g.state == PLAYING, "still playing after a clear");
        }
    }

    Game g;
    start_game(g, 0);
    g.lines = 8;
    fill_row(g, ROWS - 1, 9);
    g.current = make_turned(PIECE_I, 1, ROWS - 4, 7);
    hard_drop(g, 0);
    check(g.lines == 9 && g.level == 1, "no level-up at 9 lines");
}

void test_clear_lines() {
    Game g;
    start_game(g, 0);
    for (int n = 0; n < 2000; n++) {
        // Random rows with a hole in each, then up to 4 of them made full.
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                g.board[r][c] = rand() % 8;
        for (int r = 0; r < ROWS; r++) g.board[r][rand() % COLS] = EMPTY;
        int wanted_count = rand() % 5;
        int made = 0;
        while (made < wanted_count) {
            int r = rand() % ROWS;
            if (n % 2 == 0) r = ROWS - 1 - rand() % 5;   // often close together, like in a game
            if (n % 10 == 0 && made == 0) r = 0;         // the top row too
            if (!row_full(g, r)) {
                fill_row(g, r, -1);
                made++;
            }
        }
        // Expected: the rows that are not full, packed at the bottom in the same order.
        Game wanted = g;
        clear_board(wanted);
        int to = ROWS - 1;
        for (int r = ROWS - 1; r >= 0; r--) {
            if (row_full(g, r)) continue;
            for (int c = 0; c < COLS; c++) wanted.board[to][c] = g.board[r][c];
            to--;
        }
        int count = clear_lines(g);
        if (count != wanted_count || !same_game(g, wanted)) {
            check(false, "clear_lines on a random board");
            return;
        }
    }
    check(true, "clear_lines on random boards");

    // Two rows that are not next to each other, by hand.
    start_game(g, 0);
    fill_row(g, 19, -1);
    g.board[18][2] = PIECE_S;
    fill_row(g, 17, -1);
    g.board[16][7] = PIECE_L;
    check(clear_lines(g) == 2, "clears 2 separate rows");
    check(g.board[19][2] == PIECE_S && g.board[18][7] == PIECE_L && count_cells(g) == 2,
          "rows above each cleared row move down");
    check(g.score == 0 && g.lines == 0 && g.level == 1, "clear_lines does no scoring");
}

void test_game_over() {
    // O locks half above the top.
    Game g;
    start_game(g, 0);
    g.board[1][0] = PIECE_T;
    g.current = make_piece(PIECE_O);
    g.current.row = -1;
    g.current.col = 0;
    hard_drop(g, 0);
    check(g.state == GAME_OVER, "locking above the top ends the game");

    start_game(g, 0);
    g.board[1][0] = PIECE_T;
    g.current = make_piece(PIECE_O);
    g.current.row = -1;
    g.current.col = 0;
    update(g, 50);
    check(g.state == GAME_OVER, "locking above the top by gravity ends the game");

    // Only the empty top row of the box is above the top: not game over.
    start_game(g, 0);
    g.board[2][1] = PIECE_T;
    g.current = make_turned(PIECE_T, 2, -1, 0);
    hard_drop(g, 0);
    check(g.state == PLAYING, "an empty box row above the top is fine");

    // The new piece has no room.
    start_game(g, 0);
    for (int c = 3; c <= 6; c++) {
        g.board[0][c] = PIECE_J;
        g.board[1][c] = PIECE_J;
    }
    g.current = make_piece(PIECE_O);
    g.current.row = 10;
    g.current.col = 0;
    hard_drop(g, 0);
    check(g.state == GAME_OVER, "no room for the new piece ends the game");

    // Start again after game over.
    g.score = 5000;
    g.lines = 33;
    g.level = 4;
    start_game(g, 42.5);
    check(g.state == PLAYING, "start_game: state");
    check(board_empty(g), "start_game: empty board");
    check(g.score == 0 && g.lines == 0 && g.level == 1, "start_game: score, lines and level");
    check(g.last_fall == 42.5, "start_game: last_fall");
    check(same_piece(g.current, make_piece(g.current.type)), "start_game: current at the spawn position");
    check(same_piece(g.next, make_piece(g.next.type)), "start_game: next at the spawn position");
}

void test_pause() {
    Game g;
    start_game(g, 0);
    g.current = make_piece(PIECE_O);
    Game before = g;
    toggle_pause(g, 0.5);
    check(g.state == PAUSED, "pause");
    toggle_pause(g, 100);
    check(g.state == PLAYING, "resume");
    update(g, 100.25);
    check(g.current.row == 0, "resuming does not make the piece fall early");
    update(g, 100.35);
    check(g.current.row == 1, "time before the pause still counts");
    check(same_board(g, before) && g.score == 0 && g.next.type == before.next.type, "pause changes nothing else");

    // Pausing again and again must not hold the piece up forever.
    start_game(g, 0);
    g.current = make_piece(PIECE_O);
    double now = 0;
    for (int i = 0; i < 9; i++) {
        now += 0.1;
        toggle_pause(g, now);
        now += 5;
        toggle_pause(g, now);
        update(g, now);
    }
    check(g.current.row == 1, "many pauses add up correctly");
}

void test_other_states() {
    State states[3] = {MENU, PAUSED, GAME_OVER};
    for (int i = 0; i < 3; i++) {
        Game g;
        start_game(g, 0);
        g.current.row = 5;
        g.state = states[i];
        Game before = g;
        check(!move_piece(g, -1) && !move_piece(g, 1), "move returns false when not playing");
        check(!rotate_piece(g), "rotate returns false when not playing");
        check(!soft_drop(g, 50), "soft drop returns false when not playing");
        hard_drop(g, 50);
        update(g, 50);
        check(same_game(g, before), "nothing changes when not playing");
        if (states[i] != PAUSED) {
            toggle_pause(g, 50);
            check(same_game(g, before), "pause does nothing in the menu and after game over");
        }
    }
}

void test_ghost() {
    bool right_row = true;
    bool same_landing = true;
    bool right_points = true;
    for (int n = 0; n < 3000; n++) {
        Game g;
        start_game(g, 0);
        for (int r = 6; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++)
                if (rand() % 6 == 0) g.board[r][c] = 1 + rand() % 7;
            g.board[r][0] = EMPTY;
            g.board[r][9] = EMPTY;     // two holes and one piece: rows are rarely completed
        }
        g.current = make_turned(1 + rand() % 7, rand() % 4, rand() % 10, rand() % 10 - 2);
        if (!should_fit(g, g.current)) continue;

        Piece landed = g.current;
        while (should_fit(g, landed)) landed.row++;
        landed.row--;
        Game before = g;
        int ghost = ghost_row(g);
        if (ghost != landed.row || !same_game(g, before)) right_row = false;

        hard_drop(g, 0);
        if (g.lines > 0) continue;
        if (g.score != 2 * (ghost - before.current.row)) right_points = false;
        for (int r = 0; r < landed.size; r++)
            for (int c = 0; c < landed.size; c++)
                if (landed.shape[r][c] == 1 && g.board[ghost + r][landed.col + c] != landed.type) same_landing = false;
    }
    check(right_row, "ghost_row is the lowest row straight down");
    check(same_landing, "hard drop lands on the ghost");
    check(right_points, "hard drop points match the ghost distance");
}

// Plays random games and checks after every action that nothing is broken.
void test_random_games() {
    bool piece_fits = true, values_ok = true, no_full_row = true, score_ok = true;
    bool level_ok = true, cells_ok = true, all_end = true, frozen = true;
    int total_lines = 0;
    for (int seed = 1; seed <= 400; seed++) {
        srand(seed);
        Game g;
        double now = 0;
        start_game(g, now);
        // Odd games start with a well 3 columns wide under the spawn, so that lines do get cleared.
        if (seed % 2 == 1) {
            for (int r = 8; r < ROWS; r++) {
                fill_row(g, r, 3);
                g.board[r][4] = EMPTY;
                g.board[r][5] = EMPTY;
            }
        }
        int start_cells = count_cells(g);
        int locked = 0;
        int steps = 0;
        while (g.state != GAME_OVER && steps < 20000) {
            steps++;
            Game before = g;
            int cells_before = count_cells(g);
            now += (rand() % 100) / 500.0;
            int action = rand() % 9;
            if (action == 0) move_piece(g, -1);
            else if (action == 1) move_piece(g, 1);
            else if (action == 2) rotate_piece(g);
            else if (action == 3) soft_drop(g, now);
            else if (action == 4) hard_drop(g, now);
            else if (action == 5) toggle_pause(g, now);
            else update(g, now);

            if (g.state == PLAYING && !should_fit(g, g.current)) piece_fits = false;
            for (int r = 0; r < ROWS; r++) {
                if (g.state != GAME_OVER && row_full(g, r)) no_full_row = false;
                for (int c = 0; c < COLS; c++)
                    if (g.board[r][c] < 0 || g.board[r][c] > 7) values_ok = false;
            }
            if (g.score < before.score) score_ok = false;
            if (g.level != g.lines / 10 + 1) level_ok = false;
            if (g.state != GAME_OVER) {
                // Each lock adds 4 cells and each cleared line takes 10 away.
                if (count_cells(g) != cells_before || g.lines != before.lines) locked++;
                if (count_cells(g) != start_cells + 4 * locked - 10 * g.lines) cells_ok = false;
            }
        }
        if (g.state != GAME_OVER) all_end = false;
        Game over = g;
        hard_drop(g, now + 10);
        update(g, now + 20);
        if (!same_game(g, over)) frozen = false;
        total_lines += g.lines;
    }
    check(piece_fits, "random games: the current piece always fits");
    check(values_ok, "random games: board values are 0 to 7");
    check(no_full_row, "random games: no full row stays");
    check(score_ok, "random games: the score never goes down");
    check(level_ok, "random games: level = lines / 10 + 1");
    check(cells_ok, "random games: no cells appear or disappear");
    check(all_end, "random games: every game ends");
    check(frozen, "random games: nothing happens after game over");
    check(total_lines > 50, "random games: lines were cleared");
}

// ---------- drawing ----------

void fill_picture(Picture& p, int value) {
    for (int y = 0; y < 1000; y++)
        for (int x = 0; x < 1000; x++)
            for (int k = 0; k < 3; k++)
                p.pic[y][x][k] = value;
}

bool same_pixel(const Picture& a, const Picture& b, int x, int y) {
    return a.pic[y][x][0] == b.pic[y][x][0] && a.pic[y][x][1] == b.pic[y][x][1] && a.pic[y][x][2] == b.pic[y][x][2];
}

// True if everything outside w x h still has the value from fill_picture.
bool outside_untouched(const Picture& p, int w, int h, int value) {
    for (int y = 0; y < 1000; y++)
        for (int x = 0; x < 1000; x++)
            if (x >= w || y >= h)
                for (int k = 0; k < 3; k++)
                    if (p.pic[y][x][k] != value) return false;
    return true;
}

int changed_pixels(const Picture& p, int value) {
    int n = 0;
    for (int y = 0; y < 1000; y++)
        for (int x = 0; x < 1000; x++)
            if (p.pic[y][x][0] != value || p.pic[y][x][1] != value || p.pic[y][x][2] != value) n++;
    return n;
}

// Number of pixels of the window that differ between img and img2.
int different_pixels() {
    int n = 0;
    for (int y = 0; y < WINDOW_H; y++)
        for (int x = 0; x < WINDOW_W; x++)
            if (!same_pixel(img, img2, x, y)) n++;
    return n;
}

void test_draw_rect() {
    // x, y, w, h on a picture of 60 x 40
    int rects[14][4] = {
        {10, 5, 20, 10}, {0, 0, 60, 40}, {59, 39, 1, 1}, {-5, -5, 10, 10}, {55, 35, 20, 20},
        {-10, 10, 100, 5}, {10, -10, 5, 100}, {-50, 10, 20, 5}, {60, 10, 5, 5}, {10, 40, 5, 5},
        {10, -20, 5, 20}, {10, 10, 0, 5}, {-500, -500, 3000, 3000}, {990, 990, 50, 50}
    };
    for (int i = 0; i < 14; i++) {
        int x0 = rects[i][0], y0 = rects[i][1], w = rects[i][2], h = rects[i][3];
        fill_picture(img, 77);
        img.W = 60;
        img.H = 40;
        draw_rect(img, x0, y0, w, h, 10, 20, 30);
        bool ok = true;
        for (int y = 0; y < 1000; y++) {
            for (int x = 0; x < 1000; x++) {
                bool inside = x < 60 && y < 40 && x >= x0 && x < x0 + w && y >= y0 && y < y0 + h;
                int red = inside ? 10 : 77, green = inside ? 20 : 77, blue = inside ? 30 : 77;
                if (img.pic[y][x][0] != red || img.pic[y][x][1] != green || img.pic[y][x][2] != blue) ok = false;
            }
        }
        check(ok, "draw_rect fills exactly the part inside the picture");
    }

    // A picture that uses the whole array: writing past it would be a real memory error.
    img.W = 1000;
    img.H = 1000;
    fill_picture(img, 77);
    draw_rect(img, 990, 990, 50, 50, 1, 2, 3);
    check(changed_pixels(img, 77) == 100, "draw_rect clips at the edge of the array");
}

void test_draw_text() {
    fill_picture(img, 77);
    img.W = 200;
    img.H = 100;
    draw_text(img, 10, 10, "A", 2, 255, 0, 0);
    check(changed_pixels(img, 77) > 0, "draw_text draws something");
    fill_picture(img2, 77);
    img2.W = 200;
    img2.H = 100;
    draw_text(img2, 10, 10, "8", 2, 255, 0, 0);
    check(different_pixels() > 0, "different characters look different");

    fill_picture(img, 77);
    draw_text(img, 10, 10, "", 2, 255, 0, 0);
    check(changed_pixels(img, 77) == 0, "an empty text draws nothing");

    // Every character code, on and past every edge. The sanitizer build catches bad memory use.
    char all[256];
    for (int i = 1; i < 256; i++) all[i - 1] = (char)i;
    all[255] = '\0';
    int places[8][2] = {{-7, -7}, {195, 95}, {-3000, 10}, {10, -500}, {500, 10}, {10, 500}, {198, 0}, {0, 97}};
    for (int i = 0; i < 8; i++) {
        fill_picture(img, 77);
        draw_text(img, places[i][0], places[i][1], "SCORE 0123456789", 3, 255, 0, 0);
        draw_text(img, places[i][0], places[i][1], all, 2, 255, 0, 0);
        check(outside_untouched(img, 200, 100, 77), "draw_text stays inside the picture");
    }
    img.W = 1000;
    img.H = 1000;
    draw_text(img, 990, 995, all, 4, 255, 0, 0);
    check(true, "draw_text at the edge of the array");
}

void test_draw_game() {
    Game g;
    start_game(g, 0);
    g.current = make_piece(PIECE_T);
    State states[4] = {MENU, PLAYING, PAUSED, GAME_OVER};
    for (int i = 0; i < 4; i++) {
        g.state = states[i];
        fill_picture(img, 77);
        img.W = 0;
        img.H = 0;
        draw_game(img, g);
        check(img.W == WINDOW_W && img.H == WINDOW_H, "draw_game sets W and H");
        check(outside_untouched(img, WINDOW_W, WINDOW_H, 77), "draw_game stays inside the window");
        // Drawn over another old picture the result must be the same.
        fill_picture(img2, 200);
        draw_game(img2, g);
        check(different_pixels() == 0, "draw_game redraws the whole window");
        if (states[i] != PLAYING) {
            g.state = PLAYING;
            draw_game(img2, g);
            check(different_pixels() > 0, "menu, pause and game over look different from playing");
        }
    }

    // The menu may be drawn before any game was started.
    Game empty = {};
    empty.state = MENU;
    draw_game(img, empty);
    check(img.W == WINDOW_W, "the menu can be drawn before the first game");

    // A locked cell of every type, in every column, against an empty board.
    g.state = PLAYING;
    clear_board(g);
    draw_game(img, g);
    bool ok = true;
    for (int c = 0; c < COLS; c++) g.board[8][c] = 1 + c % 7;
    g.board[8][9] = EMPTY;
    draw_game(img2, g);
    for (int c = 0; c < COLS; c++) {
        bool same = same_pixel(img, img2, BOARD_X + c * CELL + CELL / 2, BOARD_Y + 8 * CELL + CELL / 2);
        if (same != (c == 9)) ok = false;
    }
    check(ok, "locked cells are drawn in the right place, unlike empty ones");

    // The falling piece is drawn too.
    clear_board(g);
    g.current.row = 5;
    draw_game(img2, g);
    int x = BOARD_X + (g.current.col + 1) * CELL + CELL / 2;
    check(!same_pixel(img, img2, x, BOARD_Y + 5 * CELL + CELL / 2), "the current piece is drawn");

    // Nothing of a piece that sticks out of the top is drawn above the board.
    g.current = make_turned(PIECE_I, 1, -2, 3);
    draw_game(img, g);
    ok = true;
    for (int y = 0; y < BOARD_Y - 5; y++)
        for (int px = 0; px < WINDOW_W; px++)
            if (!same_pixel(img, img2, px, y)) ok = false;
    check(ok, "a piece above the top is not drawn outside the board");

    g.score = 2147483647;
    g.best = 2147483647;
    g.lines = 2147483647;
    g.level = 214748365;
    for (int i = 0; i < 4; i++) {
        g.state = states[i];
        fill_picture(img, 77);
        draw_game(img, g);
        check(outside_untouched(img, WINDOW_W, WINDOW_H, 77), "very large numbers stay inside the window");
    }
}

void test_best_score() {
    const char name[] = "test_best.tmp";
    remove(name);
    check(load_best(name) == 0, "a missing high score file gives 0");
    check(save_best(name, 1234) && load_best(name) == 1234, "the high score is saved and loaded");
    check(save_best(name, 7) && load_best(name) == 7, "saving replaces the old file");

    const char* damaged[4] = {"", "abc", "-5", "99999999999999"};
    for (int i = 0; i < 4; i++) {
        ofstream file(name);
        file << damaged[i];
        file.close();
        check(load_best(name) == 0, "a damaged high score file gives 0");
    }
    remove(name);
    check(!save_best("no_such_folder/best.txt", 5), "saving reports a file it cannot write");

    Game g;
    check(g.best == 0, "the high score starts at 0");
    g.best = 500;
    start_game(g, 0);
    check(g.best == 500 && g.score == 0, "a new game keeps the high score");

    draw_game(img, g);
    g.best = 501;
    draw_game(img2, g);
    check(different_pixels() > 0, "the high score is drawn");
}

int main() {
    srand(1);
    test_shapes();
    test_fits();
    test_bag();
    test_move();
    test_rotate();
    test_soft_drop();
    test_hard_drop();
    test_update();
    test_line_points();
    test_clear_lines();
    test_game_over();
    test_pause();
    test_other_states();
    test_ghost();
    test_random_games();
    test_draw_rect();
    test_draw_text();
    test_draw_game();
    test_best_score();

    cout << passed << " passed, " << failed << " failed" << endl;
    if (failed > 0) return 1;
    return 0;
}
