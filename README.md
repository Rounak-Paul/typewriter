# typewriter

A terminal-based typing speed test, inspired by MonkeyType. Zero dependencies — just C11 and POSIX.

## Features

- **Typing test** with 15 / 30 / 60 second modes
- **Live WPM** and countdown timer while typing
- **Mistake tracking** — incorrect characters shown in red, extra characters highlighted
- **Backspace** to correct within current word, or go back to previous word
- **Ctrl+W** to clear the current word
- **Results screen** with WPM, raw WPM, accuracy, character/word stats
- **ASCII graph** of WPM over time
- Header-only TUI library (`include/tui.h`) using ANSI escape codes and POSIX termios

## Build

```
mkdir build && cd build
cmake ..
cmake --build .
```

## Run

```
./build/typewriter
```

## Controls

| Key | Action |
|-----|--------|
| `1` / `2` / `3` | Select 15s / 30s / 60s duration |
| `Enter` | Start test |
| any letter | Type (starts timer on first keypress) |
| `Backspace` | Delete last character (or go back a word) |
| `Ctrl+W` | Clear current word |
| `Space` | Submit word, move to next |
| `Tab` | Restart test |
| `Esc` | Quit / back to menu |