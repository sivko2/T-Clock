# T-Clock

T-Clock is a full screen terminal clock written in C++. It shows the current time in large digits (24-hour `HH:mm:ss` format) and lets you capture any number of time stamps with a single key press.

It runs on Linux, with a focus on Debian.

![T-Clock screenshot](screen.png)

## Features

- Large digital clock in 24-hour format (`HH:mm:ss`), drawn in the same cyan-blue as the shortcut keys
- Current date shown on the top border
- Runs in its own alternate screen and restores the original terminal screen on exit
- Border around the screen with shortcuts on the bottom border
- Resizes with the terminal window
- Unlimited captured times with labels you can set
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
| `--labels <LABEL1>,<LABEL2>,...,<LABELn>` | Comma separated labels for the captured times |
| `-h`, `--help`  | Show usage and exit                          |
| `-v`, `--version` | Show version and exit                      |

Example:

```sh
tclock --labels "Start,Lap 1,Lap 2,Finish"
```

## Keyboard shortcuts

| Key         | Action                                        |
|-------------|-----------------------------------------------|
| `F8`        | Show the About dialog                         |
| `F9`        | Show the Help dialog                          |
| `F10`       | Exit immediately (no confirmation)            |
| `SPACE`     | Capture the current time                      |
| `BACKSPACE` | Delete the last captured time                 |
| `DEL`       | Reset (clear) all captured times              |
| `ENTER`/`ESC` | Close an open dialog                        |

## Capturing time

Captured times are shown below the large clock, each with its label above its value. There is no limit to how many times you can capture.

- Each `SPACE` adds the current time as the next captured time. Times are not cleared or cycled automatically.
- Captured time `n` uses the `n`-th label from `--labels`. Times beyond the last label, and labels left empty (for example `--labels Start,,Finish`), are named `Time n`. With three labels, the fourth time is `Time 4`.
- Labels from `--labels` are shown from the start, with an empty value until their time is captured. A `Time n` label appears only after `SPACE` captures time `n`.
- `BACKSPACE` deletes the last captured time.
- `DEL` resets all captured times.

The times are laid out in a grid that wraps onto more rows as needed. When the window is too small for all rows, the newest rows stay visible and a `... N earlier` line shows how many earlier times are hidden.

## Versioning

The version has the format `v<MAJOR>.<MINOR>-b<BUILD>`, for example `v0.2-b1`.

- `MAJOR` is 0 and `MINOR` is 2.
- `BUILD` starts at 1 and the Makefile increases it on every build. The counter is stored in `build/build_number`, so `make clean` keeps it and `make distclean` resets it.

## Project layout

```
src/        Source code
build/      Object files, build counter and the tclock executable
Makefile    Build, clean, run and install targets
```

## License

Licensed under the Apache License 2.0. See [LICENSE](LICENSE).

Copyright Pronic Apps, Roman Verhovsek s.p.
