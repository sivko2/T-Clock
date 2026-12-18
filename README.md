# T-Clock

T-Clock is a full screen terminal clock written in C++. It shows the current time in large digits (24-hour `HH:mm:ss` format) and lets you capture up to three time stamps with a single key press.

It runs on Linux, with a focus on Debian.

## Features

- Large digital clock in 24-hour format (`HH:mm:ss`)
- Current date shown on the top border
- Runs in its own alternate screen and restores the original terminal screen on exit
- Border around the screen with shortcuts on the bottom border
- Resizes with the terminal window
- Three capture slots (Time 1, Time 2, Time 3) with labels you can set
- About and Help dialogs
- No external libraries: it uses only the C++ standard library and POSIX terminal APIs

## Requirements

- Linux (Debian or a Debian-based distribution is recommended)
- A C++17 compiler (`g++` or `clang++`)
- `make`

On Debian or Ubuntu:

```sh
sudo apt install build-essential
```

## Building

```sh
make            # Build build/tclock
make clean      # Remove build artifacts (keeps the build number counter)
make distclean  # Remove the whole build directory, including the counter
make run        # Build and start the application
sudo make install   # Install to /usr/local/bin/tclock
```

The executable is written to `build/tclock`. To install somewhere else, set `PREFIX`, for example `make install PREFIX=$HOME/.local`.

## Usage

```sh
tclock [options]
```

| Option          | Description                                  |
|-----------------|----------------------------------------------|
| `--t1 <text>`   | Label for Time 1 (default: `Time 1`)         |
| `--t2 <text>`   | Label for Time 2 (default: `Time 2`)         |
| `--t3 <text>`   | Label for Time 3 (default: `Time 3`)         |
| `-h`, `--help`  | Show usage and exit                          |
| `-v`, `--version` | Show version and exit                      |

Example:

```sh
tclock --t1 Start --t2 Lap --t3 Finish
```

## Keyboard shortcuts

| Key         | Action                                        |
|-------------|-----------------------------------------------|
| `F8`        | Show the About dialog                         |
| `F9`        | Show the Help dialog                          |
| `F10`       | Exit immediately (no confirmation)            |
| `SPACE`     | Capture the current time                      |
| `BACKSPACE` | Delete the last captured time                 |
| `ENTER`/`ESC` | Close an open dialog                        |

## Capturing time

Below the large clock there are three slots: Time 1 on the left, Time 2 in the center and Time 3 on the right. Each slot shows its label above its value, and all values are empty at start.

- The first `SPACE` sets Time 1 to the current time.
- The next `SPACE` sets Time 2, and the one after that sets Time 3.
- One more `SPACE` clears all three times.
- `BACKSPACE` deletes the last time that was set and moves back to the previous slot.

## Versioning

The version has the format `v<MAJOR>.<MINOR>-b<BUILD>`, for example `v0.1-b1`.

- `MAJOR` is 0 and `MINOR` is 1.
- `BUILD` starts at 1 and the Makefile increases it on every build. The counter is stored in `build/build_number`, so `make clean` keeps it and `make distclean` resets it.

## Project layout

```
src/        Source code
build/      Object files, build counter and the tclock executable
Makefile    Build, clean, run and install targets
```

## License

Licensed under the Apache License 2.0. See [LICENSE](LICENSE).

Copyright Pronic Apps, Roman Verhocvsek s.p.
