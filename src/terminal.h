// Low level terminal handling (raw mode, alternate screen, input decoding)
#ifndef TCLOCK_TERMINAL_H
#define TCLOCK_TERMINAL_H

#include <cstddef>
#include <string>
#include <termios.h>
#include <vector>

// Keys and input actions recognized by the application
enum class KeyCode
{
    // No usable event
    NONE,
    // Function key F8
    F8,
    // Function key F9
    F9,
    // Function key F10
    F10,
    // Space bar
    SPACE,
    // Backspace key
    BACKSPACE,
    // Delete key
    DELETE,
    // Enter / Return key
    ENTER,
    // Escape key
    ESCAPE,
    // Left mouse button press
    MOUSE_CLICK,
    // Any other key that the application ignores
    OTHER
};

// Single decoded input event
struct InputEvent
{
    // Decoded key or action
    KeyCode key;
    // Zero based column of a mouse click, -1 when not a mouse event
    int mouse_x;
    // Zero based row of a mouse click, -1 when not a mouse event
    int mouse_y;
};

// Owns the terminal state while the application runs
class Terminal
{
public:
    // Creates an inactive terminal object
    Terminal();

    // Restores the terminal if it is still active
    ~Terminal();

    // Switches to raw mode and the alternate screen
    bool start();

    // Restores the original terminal mode and screen
    void stop();

    // Reads the current terminal size
    void get_size(int& width, int& height) const;

    // Writes raw text to the terminal
    void write_text(const std::string& text) const;

    // Waits until input is available or the timeout expires
    bool wait_for_input(int timeout_ms) const;

    // Reads and decodes all available input events
    std::vector<InputEvent> read_events();

private:
    // Appends all immediately available bytes to the pending buffer
    void read_available();

    // Decodes one event from the pending buffer
    std::size_t parse_event(std::size_t position, InputEvent& event) const;

    // Terminal attributes before the application started
    struct termios original_termios;

    // True while raw mode and the alternate screen are active
    bool started;

    // Bytes received but not yet decoded
    std::string pending_input;
};

#endif
