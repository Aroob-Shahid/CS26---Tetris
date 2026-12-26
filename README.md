# CS26B Tetris Project

**Name:** Aroob Shahid

**Roll Number:** BSCS26044

**Deadline:** 16 December 2026

---

## About

Play the classic Tetris game and understand how it is played and all of its rules. Then
use the boilerplate code here to design your own implementation and the interface of the
game in C++. The helper files open a window, show your `Picture`, and read the keyboard
and mouse. Everything else is up to you.
Read `manual/manual.pdf` for the full project description.

## Files

| File | What it is |
|------|------------|
| `picture.h` | The `Picture` struct that the window shows. You may change and extend it. |
| `helper.h`, `helper.cpp` | Helper functions for the window, keyboard, mouse and time. **Do not change these.** |
| `tetris.cpp` | `main()`: the window loop and the keyboard controls. |
| `game.h`, `game.cpp` | The rules: pieces, moving, rotating, falling, clearing lines, score, levels and the high score file. No drawing or keyboard here. |
| `draw.h`, `draw.cpp` | Draws the board, pieces, side panel, text and messages into the `Picture`. |
| `tests.cpp` | Checks the rules and the drawing without opening a window. |

## 1. Install raylib (once)

**Windows**
1. Download the raylib installer from https://www.raylib.com (click *Download*; if a donation box appears you can skip it).
2. Run it and keep the default folder `C:\raylib`. It also installs a `g++` compiler (w64devkit).

**macOS**
1. Install Homebrew from https://brew.sh if you do not have it.
2. Run: `brew install raylib`

**Linux**
- Fedora: `sudo dnf install raylib-devel`
- Arch: `sudo pacman -S raylib`
- Ubuntu / Debian / WSL (build from source):
  ```
  sudo apt install build-essential git libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
  git clone --depth 1 https://github.com/raysan5/raylib.git
  cd raylib/src
  make PLATFORM=PLATFORM_DESKTOP
  sudo make install
  ```

## 2. Compile and run

**Windows**: open `C:\raylib\w64devkit\w64devkit.exe`, `cd` into your project folder, then:
```
g++ tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./tetris_app.exe
```

**macOS**: open Terminal, `cd` into your project folder, then:
```
g++ -std=c++17 tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib
./tetris_app
```

**Linux**: open a terminal, `cd` into your project folder, then:
```
g++ -std=c++17 tetris.cpp game.cpp draw.cpp helper.cpp -o tetris_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./tetris_app
```

If you add your own `.cpp` files, add them to the command, e.g. `g++ tetris.cpp game.cpp draw.cpp helper.cpp board.cpp ...`

**Run the tests** (they do not need raylib):
```
g++ -std=c++17 tests.cpp game.cpp draw.cpp -o tests && ./tests
```

## Helper functions at a glance

```cpp
bool display(Picture& img, int fps);   // show img; returns false when the window is closed
void close_display();                  // close the window yourself

Position get_mouse_pos();              // mouse .x and .y
bool is_mouse_left_down();             // held   (every frame)
bool is_mouse_left_pressed();          // clicked (once)
bool is_mouse_right_down();
bool is_mouse_right_pressed();

bool is_key_down(int key);             // held   (every frame), e.g. is_key_down('A')
bool is_key_pressed(int key);          // pressed (once),      e.g. is_key_pressed(257) for Enter

double get_time();                     // seconds since the window opened
```
The key code table is at the bottom of `helper.h` and at the end of the manual.

## Tips

- `img.pic[y][x][c]`: **row first, then column**. `(0,0)` is the **top-left** corner. `c` is 0 = red, 1 = green, 2 = blue (0–255).
- Keep your `Picture` variables **global** and pass them to functions **by reference** (`Picture& img`). A picture is about 3 MB.
- Always check that `x` and `y` are inside `0..W-1` and `0..H-1` before writing a pixel.
- Redraw the whole picture every frame: background first, then the board and the pieces on top.
- Use `get_time()` to decide when the piece falls one more row, not the number of frames.
- Use `is_key_pressed` when something should happen **once** per press (e.g. rotate), and `is_key_down` when it should keep happening while held (e.g. soft drop).
- Do not use `std::cin` inside the `display` loop. The window freezes while it waits.
- Esc does **not** close the window, so you can use it in your program.

## Common problems

| Problem | Fix |
|---------|-----|
| `raylib.h: No such file or directory` | raylib is not installed, or the `-I`/`-L` paths in the command are wrong. |
| `undefined reference to display(...)` | You forgot `helper.cpp` (or one of your files) in the `g++` command. |
| Program crashes at start | A `Picture` declared inside a function, or passed without `&`. Make it global. |
| Program crashes when a piece reaches the edge | You are writing outside the picture or the board array. Check bounds. |
| One key press moves or rotates the piece many times | Use `is_key_pressed` instead of `is_key_down`. |
| Pieces fall faster or slower on another computer | Use `get_time()` for the fall timing instead of counting frames. |

## Submission

Put your roll number in a comment at the very top of **every** file you write (e.g. `// Roll number: 26XXXXX`).
Leave the helper files unchanged; they do not need it. Keep all your source files (`.cpp`/`.h`, including the helper files)
in a Git repository and push it to GitHub. **Submit the link to your repository** before the deadline.
Make sure the repository is accessible to the course staff. Do not commit `.exe` or other compiled files.

**Commit frequently.** Your commit history is used to see how your project progressed, and
**regular, meaningful commits carry marks**. A project pushed in one or two commits at the end
will lose these marks.

---

## My Project

**How to use my program (controls):**

| Key | Action |
|-----|--------|
| Enter | Start from the menu, or play again after game over |
| Left / Right or A / D | Move the piece (hold to repeat) |
| Up or W | Rotate clockwise |
| Down or S | Soft drop (hold to repeat) |
| Space | Hard drop |
| P or Esc | Pause and resume |
| R | Restart |
| Q | Quit |

**Features that work:**

- 10 x 20 board with all 7 pieces, each in its own colour
- Moving, rotating and falling, with checks for the walls, the floor and the locked pieces
- Full lines are cleared, and the score depends on how many lines are cleared at once and on the level
- The level goes up every 10 lines and the pieces fall faster
- Side panel with the score, best score, lines, level, next piece and controls
- Menu, pause and game over screens
- Tests for the rules in `tests.cpp`

**Extra features (bonus):**

- Ghost piece: an outline shows where the piece will land
- Hard drop with Space
- Pause
- High score: kept in `highscore.txt` after the game is closed
- 7-bag random pieces: every piece comes once in each group of 7

**Known problems / things that do not work:**

- There is no hold piece
- There is no sound
- The high score is saved in the folder the game is started from, so starting it from another folder begins at 0
- Rotation near a wall only tries simple sideways shifts, not the official rotation system
