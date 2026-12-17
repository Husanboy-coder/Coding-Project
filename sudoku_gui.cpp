#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <array>
#include <string>
#include <cstring>
#include <cstdio>
#include <algorithm>

struct Cell {
    int value = 0;
    bool fixed = false;
};

using Board = std::array<std::array<Cell, 9>, 9>;

static const int PUZZLES[][81] = {
    {
        5,3,0, 0,7,0, 0,0,0,
        6,0,0, 1,9,5, 0,0,0,
        0,9,8, 0,0,0, 0,6,0,
        8,0,0, 0,6,0, 0,0,3,
        4,0,0, 8,0,3, 0,0,1,
        7,0,0, 0,2,0, 0,0,6,
        0,6,0, 0,0,0, 2,8,0,
        0,0,0, 4,1,9, 0,0,5,
        0,0,0, 0,8,0, 0,7,9
    },
    {
        0,0,0, 2,6,0, 7,0,1,
        6,8,0, 0,7,0, 0,9,0,
        1,9,0, 0,0,4, 5,0,0,
        8,2,0, 1,0,0, 0,4,0,
        0,0,4, 6,0,2, 9,0,0,
        0,5,0, 0,0,3, 0,2,8,
        0,0,9, 3,0,0, 0,7,4,
        0,4,0, 0,5,0, 0,3,6,
        7,0,3, 0,1,8, 0,0,0
    },
    {
        0,2,0, 6,0,8, 0,0,0,
        5,8,0, 0,0,9, 7,0,0,
        0,0,0, 0,4,0, 0,0,0,
        3,7,0, 0,0,0, 5,0,0,
        6,0,0, 0,0,0, 0,0,4,
        0,0,8, 0,0,0, 0,1,3,
        0,0,0, 0,2,0, 0,0,0,
        0,0,9, 8,0,0, 0,3,6,
        0,0,0, 3,0,6, 0,9,0
    }
};
static const int PUZZLE_COUNT = 3;

void loadPuzzle(Board &board, int index) {
    const int *p = PUZZLES[index % PUZZLE_COUNT];
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            int v = p[r * 9 + c];
            board[r][c].value = v;
            board[r][c].fixed = (v != 0);
        }
    }
}

bool isValidPlacement(const Board &board, int row, int col, int val) {
    if (val == 0) return true;
    for (int c = 0; c < 9; c++)
        if (c != col && board[row][c].value == val) return false;
    for (int r = 0; r < 9; r++)
        if (r != row && board[r][col].value == val) return false;
    int br = (row / 3) * 3, bc = (col / 3) * 3;
    for (int r = br; r < br + 3; r++)
        for (int c = bc; c < bc + 3; c++)
            if ((r != row || c != col) && board[r][c].value == val) return false;
    return true;
}

bool isSolved(const Board &board) {
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            int v = board[r][c].value;
            if (v == 0) return false;
            if (!isValidPlacement(board, r, c, v)) return false;
        }
    }
    return true;
}

bool findEmpty(const Board &board, int &row, int &col) {
    for (row = 0; row < 9; row++)
        for (col = 0; col < 9; col++)
            if (board[row][col].value == 0) return true;
    return false;
}

bool solve(Board &board) {
    int row, col;
    if (!findEmpty(board, row, col)) return true;
    for (int val = 1; val <= 9; val++) {
        if (isValidPlacement(board, row, col, val)) {
            board[row][col].value = val;
            if (solve(board)) return true;
            board[row][col].value = 0;
        }
    }
    return false;
}

// ---- GUI ----
struct App {
    Display *dpy = nullptr;
    int screen = 0;
    Window win = 0;
    GC gc = 0;
    XFontStruct *font = nullptr;
    XFontStruct *fontBold = nullptr;

    unsigned long colBg = 0;
    unsigned long colGrid = 0;
    unsigned long colGridBold = 0;
    unsigned long colFixed = 0;
    unsigned long colUser = 0;
    unsigned long colConflict = 0;
    unsigned long colSelect = 0;
    unsigned long colSelectFixed = 0;
    unsigned long colText = 0;
    unsigned long colButton = 0;
    unsigned long colButtonText = 0;
    unsigned long colStatus = 0;

    Board board;
    int puzzleIndex = 0;
    int selR = 0, selC = 0;
    std::string status = "Click a cell, then type 1-9. Use buttons below for actions.";

    static constexpr int CELL = 56;
    static constexpr int GRID_X = 30;
    static constexpr int GRID_Y = 70;
    static constexpr int GRID_SIZE = CELL * 9;
    static constexpr int WIN_W = GRID_X * 2 + GRID_SIZE;
    static constexpr int WIN_H = GRID_Y + GRID_SIZE + 140;
};

unsigned long allocColor(Display *dpy, int screen, const char *name, unsigned long fallback) {
    Colormap cmap = DefaultColormap(dpy, screen);
    XColor c, exact;
    if (XAllocNamedColor(dpy, cmap, name, &c, &exact)) return c.pixel;
    return fallback;
}

void initColors(App &a) {
    unsigned long black = BlackPixel(a.dpy, a.screen);
    unsigned long white = WhitePixel(a.dpy, a.screen);
    a.colBg = allocColor(a.dpy, a.screen, "#f5f5f5", white);
    a.colGrid = allocColor(a.dpy, a.screen, "#888888", black);
    a.colGridBold = allocColor(a.dpy, a.screen, "#222222", black);
    a.colFixed = allocColor(a.dpy, a.screen, "#1a1a1a", black);
    a.colUser = allocColor(a.dpy, a.screen, "#1565c0", black);
    a.colConflict = allocColor(a.dpy, a.screen, "#d32f2f", black);
    a.colSelect = allocColor(a.dpy, a.screen, "#bbdefb", white);
    a.colSelectFixed = allocColor(a.dpy, a.screen, "#cfd8dc", white);
    a.colText = allocColor(a.dpy, a.screen, "#222222", black);
    a.colButton = allocColor(a.dpy, a.screen, "#3949ab", black);
    a.colButtonText = allocColor(a.dpy, a.screen, "#ffffff", white);
    a.colStatus = allocColor(a.dpy, a.screen, "#333333", black);
}

void drawTextCentered(App &a, int x, int y, int w, int h, const std::string &text, unsigned long color, bool bold) {
    XSetForeground(a.dpy, a.gc, color);
    XFontStruct *f = (bold && a.fontBold) ? a.fontBold : a.font;
    if (f) XSetFont(a.dpy, a.gc, f->fid);
    int dir, asc, desc;
    XCharStruct overall;
    XTextExtents(f ? f : a.font, text.c_str(), (int)text.size(), &dir, &asc, &desc, &overall);
    int tx = x + (w - overall.width) / 2;
    int ty = y + (h + asc - desc) / 2;
    XDrawString(a.dpy, a.win, a.gc, tx, ty, text.c_str(), (int)text.size());
}

void drawRect(App &a, int x, int y, int w, int h, unsigned long color, bool fill) {
    XSetForeground(a.dpy, a.gc, color);
    if (fill) XFillRectangle(a.dpy, a.win, a.gc, x, y, w, h);
    else XDrawRectangle(a.dpy, a.win, a.gc, x, y, w, h);
}

struct Button {
    int x, y, w, h;
    std::string label;
    std::string action;
};

std::array<Button, 5> getButtons() {
    int y = App::GRID_Y + App::GRID_SIZE + 55;
    int x = App::GRID_X;
    int w = 90;
    int h = 34;
    int gap = 12;
    return {{
        {x + 0*(w+gap), y, w, h, "Check", "check"},
        {x + 1*(w+gap), y, w, h, "Solve", "solve"},
        {x + 2*(w+gap), y, w, h, "New", "new"},
        {x + 3*(w+gap), y, w, h, "Clear", "clear"},
        {x + 4*(w+gap), y, w, h, "Quit", "quit"},
    }};
}

void draw(App &a) {
    // background
    drawRect(a, 0, 0, App::WIN_W, App::WIN_H, a.colBg, true);

    // title
    drawTextCentered(a, 0, 10, App::WIN_W, 30, "SUDOKU", a.colFixed, true);
    drawTextCentered(a, 0, 38, App::WIN_W, 20, "A visual C++ (X11) Sudoku game", a.colStatus, false);

    // cells
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            int x = App::GRID_X + c * App::CELL;
            int y = App::GRID_Y + r * App::CELL;
            bool selected = (r == a.selR && c == a.selC);
            unsigned long bg = a.colBg;
            if (selected) bg = a.board[r][c].fixed ? a.colSelectFixed : a.colSelect;
            drawRect(a, x + 1, y + 1, App::CELL - 1, App::CELL - 1, bg, true);

            int v = a.board[r][c].value;
            if (v != 0) {
                bool conflict = !isValidPlacement(a.board, r, c, v);
                unsigned long color = a.colUser;
                if (conflict) color = a.colConflict;
                else if (a.board[r][c].fixed) color = a.colFixed;
                char buf[2] = { (char)('0' + v), '\0' };
                drawTextCentered(a, x, y, App::CELL, App::CELL, buf, color, a.board[r][c].fixed);
            }
        }
    }

    // grid lines
    for (int i = 0; i <= 9; i++) {
        bool bold = (i % 3 == 0);
        XSetForeground(a.dpy, a.gc, bold ? a.colGridBold : a.colGrid);
        // vertical
        int x = App::GRID_X + i * App::CELL;
        if (bold) {
            XFillRectangle(a.dpy, a.win, a.gc, x - 1, App::GRID_Y - 1, 3, App::GRID_SIZE + 3);
        } else {
            XDrawLine(a.dpy, a.win, a.gc, x, App::GRID_Y, x, App::GRID_Y + App::GRID_SIZE);
        }
        // horizontal
        int y = App::GRID_Y + i * App::CELL;
        if (bold) {
            XFillRectangle(a.dpy, a.win, a.gc, App::GRID_X - 1, y - 1, App::GRID_SIZE + 3, 3);
        } else {
            XDrawLine(a.dpy, a.win, a.gc, App::GRID_X, y, App::GRID_X + App::GRID_SIZE, y);
        }
    }

    // buttons
    for (auto &b : getButtons()) {
        drawRect(a, b.x, b.y, b.w, b.h, a.colButton, true);
        drawTextCentered(a, b.x, b.y, b.w, b.h, b.label, a.colButtonText, false);
    }

    // status
    XSetForeground(a.dpy, a.gc, a.colStatus);
    if (a.font) XSetFont(a.dpy, a.gc, a.font->fid);
    XDrawString(a.dpy, a.win, a.gc, App::GRID_X, App::GRID_Y + App::GRID_SIZE + 115,
                a.status.c_str(), (int)a.status.size());

    XFlush(a.dpy);
}

void pickCell(App &a, int mx, int my) {
    int gx = mx - App::GRID_X;
    int gy = my - App::GRID_Y;
    if (gx >= 0 && gy >= 0 && gx < App::GRID_SIZE && gy < App::GRID_SIZE) {
        a.selC = gx / App::CELL;
        a.selR = gy / App::CELL;
        if (a.selC < 0) a.selC = 0;
        if (a.selC > 8) a.selC = 8;
        if (a.selR < 0) a.selR = 0;
        if (a.selR > 8) a.selR = 8;
    }
}

std::string handleAction(App &a, const std::string &action) {
    if (action == "check") {
        bool complete = true, conflicts = false;
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++) {
                if (a.board[r][c].value == 0) complete = false;
                else if (!isValidPlacement(a.board, r, c, a.board[r][c].value)) conflicts = true;
            }
        if (conflicts) return "There are conflicts (red numbers).";
        if (!complete) return "No conflicts so far, but the board is not complete.";
        return "Correct! Puzzle solved.";
    } else if (action == "solve") {
        Board solved = a.board;
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                if (!solved[r][c].fixed) solved[r][c].value = 0;
        if (solve(solved)) { a.board = solved; return "Solved by backtracking algorithm."; }
        return "No solution found.";
    } else if (action == "new") {
        a.puzzleIndex = (a.puzzleIndex + 1) % PUZZLE_COUNT;
        loadPuzzle(a.board, a.puzzleIndex);
        a.selR = 0; a.selC = 0;
        for (int r = 0; r < 9; r++) for (int c = 0; c < 9; c++)
            if (!a.board[r][c].fixed) { a.selR = r; a.selC = c; goto done; }
        done:
        return "New puzzle loaded.";
    } else if (action == "clear") {
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                if (!a.board[r][c].fixed) a.board[r][c].value = 0;
        return "Cleared your entries.";
    }
    return a.status;
}

int main() {
    App a;
    a.dpy = XOpenDisplay(nullptr);
    if (!a.dpy) {
        std::fprintf(stderr, "Error: cannot open X display. Run this from a graphical session.\n");
        return 1;
    }
    a.screen = DefaultScreen(a.dpy);
    unsigned long black = BlackPixel(a.dpy, a.screen);
    unsigned long white = WhitePixel(a.dpy, a.screen);

    a.win = XCreateSimpleWindow(a.dpy, RootWindow(a.dpy, a.screen),
                                100, 100, App::WIN_W, App::WIN_H, 0, black, white);
    XStoreName(a.dpy, a.win, "Sudoku - C++ GUI");
    XSelectInput(a.dpy, a.win, ExposureMask | KeyPressMask | ButtonPressMask | StructureNotifyMask);

    // handle window close button
    Atom wmDelete = XInternAtom(a.dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(a.dpy, a.win, &wmDelete, 1);

    a.gc = XCreateGC(a.dpy, a.win, 0, nullptr);

    // fonts
    a.font = XLoadQueryFont(a.dpy, "-*-helvetica-medium-r-normal--18-*-*-*-*-*-*-*");
    if (!a.font) a.font = XLoadQueryFont(a.dpy, "fixed");
    a.fontBold = XLoadQueryFont(a.dpy, "-*-helvetica-bold-r-normal--24-*-*-*-*-*-*-*");
    if (!a.fontBold) a.fontBold = a.font;

    initColors(a);
    loadPuzzle(a.board, a.puzzleIndex);
    // select first editable cell
    for (int r = 0; r < 9; r++) for (int c = 0; c < 9; c++)
        if (!a.board[r][c].fixed) { a.selR = r; a.selC = c; goto initdone; }
    initdone:

    XMapWindow(a.dpy, a.win);

    bool running = true;
    while (running) {
        XEvent e;
        XNextEvent(a.dpy, &e);

        if (e.type == Expose) {
            if (e.xexpose.count == 0) draw(a);
        } else if (e.type == ConfigureNotify) {
            // keep simple; no resize handling needed
        } else if (e.type == ClientMessage) {
            if ((Atom)e.xclient.data.l[0] == wmDelete) running = false;
        } else if (e.type == ButtonPress) {
            int mx = e.xbutton.x;
            int my = e.xbutton.y;
            // check buttons
            bool onButton = false;
            for (auto &b : getButtons()) {
                if (mx >= b.x && mx <= b.x + b.w && my >= b.y && my <= b.y + b.h) {
                    if (b.action == "quit") { running = false; }
                    else { a.status = handleAction(a, b.action); }
                    onButton = true;
                    break;
                }
            }
            if (!onButton) pickCell(a, mx, my);
            draw(a);
        } else if (e.type == KeyPress) {
            char buf[8] = {0};
            KeySym ks;
            XLookupString(&e.xkey, buf, sizeof(buf), &ks, nullptr);

            if (ks == XK_Escape || ks == XK_q || ks == XK_Q) {
                running = false;
            } else if (ks == XK_Left) { a.selC = (a.selC + 8) % 9; }
            else if (ks == XK_Right) { a.selC = (a.selC + 1) % 9; }
            else if (ks == XK_Up) { a.selR = (a.selR + 8) % 9; }
            else if (ks == XK_Down) { a.selR = (a.selR + 1) % 9; }
            else if (ks == XK_BackSpace || ks == XK_Delete || ks == XK_0 || buf[0] == '0') {
                if (a.board[a.selR][a.selC].fixed) a.status = "Cannot clear a fixed cell.";
                else { a.board[a.selR][a.selC].value = 0; a.status = "Cell cleared."; }
            } else if (buf[0] >= '1' && buf[0] <= '9') {
                if (a.board[a.selR][a.selC].fixed) {
                    a.status = "Cannot change a fixed cell.";
                } else {
                    a.board[a.selR][a.selC].value = buf[0] - '0';
                    if (!isValidPlacement(a.board, a.selR, a.selC, a.board[a.selR][a.selC].value))
                        a.status = "Conflict! That number breaks Sudoku rules.";
                    else if (isSolved(a.board))
                        a.status = "Solved! Great job!";
                    else
                        a.status = " ";
                }
            } else if (ks == XK_c || ks == XK_C) { a.status = handleAction(a, "check"); }
            else if (ks == XK_s || ks == XK_S) { a.status = handleAction(a, "solve"); }
            else if (ks == XK_n || ks == XK_N) { a.status = handleAction(a, "new"); }
            else if (ks == XK_r || ks == XK_R) { a.status = handleAction(a, "clear"); }

            draw(a);
        }
    }

    if (a.font && a.font != a.fontBold) XFreeFont(a.dpy, a.font);
    if (a.fontBold) XFreeFont(a.dpy, a.fontBold);
    XFreeGC(a.dpy, a.gc);
    XDestroyWindow(a.dpy, a.win);
    XCloseDisplay(a.dpy);
    return 0;
}
