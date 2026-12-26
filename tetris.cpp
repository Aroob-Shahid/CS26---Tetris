// Roll number: BSCS26044
// Build and run
// g++ tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
// ./tetris_app.exe
#include "helper.h"
#include "game.h"
#include "draw.h"
#include <cstdlib>
#include <ctime>
#include <iostream>
using namespace std;

const int KEY_SPACE = 32;
const int KEY_ESC = 256;
const int KEY_ENTER = 257;
const int KEY_RIGHT = 262;
const int KEY_LEFT = 263;
const int KEY_DOWN = 264;
const int KEY_UP = 265;

const double FIRST_REPEAT = 0.17;   // seconds a move key is held before it repeats
const double NEXT_REPEAT = 0.05;    // seconds between repeats

const char BEST_FILE[] = "highscore.txt";

Picture img;
Game game;   // global, so it starts as all zeros: state MENU

static int direction = 0;       // -1 = moving left, +1 = moving right, 0 = no key
static double next_move = 0;    // time of the next repeated move
static double next_drop = 0;    // time of the next repeated soft drop

static void start_moving(int new_direction, double now) {
    direction = new_direction;
    next_move = now + FIRST_REPEAT;
    move_piece(game, direction);
}

static void play_keys(double now) {
    bool left = is_key_down(KEY_LEFT) || is_key_down('A');
    bool right = is_key_down(KEY_RIGHT) || is_key_down('D');

    if (is_key_pressed(KEY_LEFT) || is_key_pressed('A')) {
        start_moving(-1, now);
    } else if (is_key_pressed(KEY_RIGHT) || is_key_pressed('D')) {
        start_moving(1, now);
    } else if ((direction == -1 && !left) || (direction == 1 && !right)) {
        direction = 0;
    } else if (direction != 0 && now >= next_move) {
        move_piece(game, direction);
        next_move = now + NEXT_REPEAT;
    }

    if (is_key_pressed(KEY_UP) || is_key_pressed('W')) {
        rotate_piece(game);
    }

    bool down_pressed = is_key_pressed(KEY_DOWN) || is_key_pressed('S');
    bool down_held = is_key_down(KEY_DOWN) || is_key_down('S');
    if (down_pressed || (down_held && now >= next_drop)) {
        soft_drop(game, now);
        next_drop = now + NEXT_REPEAT;
    }

    // Last, so the other keys of this frame still move the old piece, not the next one.
    if (is_key_pressed(KEY_SPACE)) {
        hard_drop(game, now);
    }
}

static int saved_best = 0;      // the best score that is already in the file

static void store_best() {
    if (game.best == saved_best) return;
    if (!save_best(BEST_FILE, game.best)) cout << "Could not save the high score\n";
    saved_best = game.best;
}

int main() {
    srand(time(0));
    game.best = load_best(BEST_FILE);
    saved_best = game.best;
    draw_game(img, game);   // sets the picture size before the window opens

    while (display(img, 60)) {
        double now = get_time();
        bool enter = is_key_pressed(KEY_ENTER);
        bool restart = is_key_pressed('R');

        if (is_key_pressed('Q')) {
            close_display();
            break;
        }
        if ((enter && (game.state == MENU || game.state == GAME_OVER)) || (restart && game.state != MENU)) {
            start_game(game, now);
        } else if (is_key_pressed('P') || is_key_pressed(KEY_ESC)) {
            toggle_pause(game, now);
        } else if (game.state == PLAYING) {
            play_keys(now);
        }

        update(game, now);
        if (game.score > game.best) game.best = game.score;
        if (game.state == GAME_OVER) store_best();
        draw_game(img, game);
    }

    store_best();   // also when the player quits in the middle of a game
    return 0;
}


/*
Build and run on Windows (in the w64devkit terminal that comes with the raylib installer):
g++ tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./tetris_app.exe

Build and run on macOS:
g++ -std=c++17 tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib
./tetris_app

Build and run on Linux:
g++ -std=c++17 -O2 tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./tetris_app
*/
