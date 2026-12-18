// Main T-Clock application: layout, drawing and key handling
#ifndef TCLOCK_CLOCK_APP_H
#define TCLOCK_CLOCK_APP_H

#include <array>
#include <ctime>
#include <string>
#include <vector>

#include "screen.h"
#include "terminal.h"

// Number of capturable times shown below the main clock
#define TCLOCK_CAPTURE_SLOTS 3

// Full screen terminal clock application
class ClockApp
{
public:
    // Creates the application with labels for the captured times
    explicit ClockApp(const std::array<std::string, TCLOCK_CAPTURE_SLOTS>& time_labels);

    // Runs the main loop until the user exits
    int run();

private:
    // Dialogs that can be shown above the clock
    enum class DialogMode
    {
        // No dialog is open
        NONE,
        // About dialog
        ABOUT,
        // Help dialog
        HELP
    };

    // Handles one input event
    void handle_event(const InputEvent& event);

    // Stores the current time into the next free slot
    void capture_time();

    // Removes the most recently captured time
    void delete_time();

    // Redraws the whole screen
    void draw();

    // Draws the application title and date on the top border
    void draw_top_border(int width, const std::tm& local_time);

    // Draws the shortcuts on the bottom border
    void draw_shortcuts(int width, int height);

    // Draws the large clock and captured times
    void draw_clock_area(int width, int height, const std::tm& local_time);

    // Draws a dialog with a CLOSE button
    void draw_dialog(const std::string& title, const std::vector<std::string>& lines, bool center_lines);

    // Terminal used for input and output
    Terminal terminal;

    // Off-screen buffer
    Screen screen;

    // Frame characters (UTF-8 or ASCII)
    BoxChars box;

    // Labels shown above the captured times
    std::array<std::string, TCLOCK_CAPTURE_SLOTS> labels;

    // Captured time values (empty when not set)
    std::array<std::string, TCLOCK_CAPTURE_SLOTS> captured_times;

    // Number of captured times currently set
    int captured_count;

    // Currently open dialog
    DialogMode dialog;

    // False when the application should exit
    bool running;

    // True when the screen must be redrawn
    bool needs_redraw;

    // Column of the dialog CLOSE button
    int button_x;

    // Row of the dialog CLOSE button
    int button_y;

    // Width of the dialog CLOSE button
    int button_width;
};

#endif
