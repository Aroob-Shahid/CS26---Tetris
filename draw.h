// Roll number: BSCS26044
#ifndef DRAW_H
#define DRAW_H

#include "picture.h"
#include "game.h"

const int CELL = 30;            // pixels per board cell
const int BOARD_X = 20;         // top-left corner of the board
const int BOARD_Y = 20;
const int WINDOW_W = 520;
const int WINDOW_H = 640;

void draw_rect(Picture& img, int x, int y, int w, int h, int r, int g, int b);   // clipped to the picture
void draw_text(Picture& img, int x, int y, const char text[], int scale, int r, int g, int b);
void draw_game(Picture& img, const Game& g);    // redraws the whole picture for the current state

#endif
