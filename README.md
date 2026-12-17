# Sudoku (C++ / X11)

A Sudoku game with a graphical interface, written in C++ with Xlib. It includes three puzzles, conflict highlighting and a backtracking solver.

## Requirements

- Linux with a graphical desktop (or Windows with WSL, see below)
- A C++11 compiler (g++)
- X11 development library

## Build and run

Ubuntu / Debian:

```bash
sudo apt update
sudo apt install g++ libx11-dev
g++ -std=c++11 sudoku_gui.cpp -o sudoku -lX11
./sudoku
```

Fedora: install the packages with `sudo dnf install gcc-c++ libX11-devel`, then use the same last two commands.

## Windows

The program does not build with Visual Studio, because Windows has no X11 headers. Use WSL 2 on Windows 11, or Windows 10 build 19044 or newer:

1. In PowerShell (as administrator), run `wsl --install`, then restart. If WSL is already installed, run `wsl --update`.
2. Open Ubuntu, go to the project folder and follow the Ubuntu steps above.

## Controls

| Action | Input |
|---|---|
| Select a cell | Mouse click or arrow keys |
| Enter a number | 1–9 |
| Erase a cell | 0, Backspace or Delete |
| Check the board | C or “Check” |
| Solve | S or “Solve” |
| Next puzzle | N or “New” |
| Clear all your entries | R or “Clear” |
| Quit | Q, Esc or “Quit” |
