// Low level terminal handling implementation
#include "terminal.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

// Escape sequence: alternate screen, hide cursor, no auto wrap, SGR mouse reporting, clear screen
static const char* const ENTER_SEQUENCE_PTR = "\x1b[?1049h\x1b[?25l\x1b[?7l\x1b[?1000h\x1b[?1006h\x1b[0m\x1b[2J\x1b[H";

// Escape sequence: disable mouse, reset colors, auto wrap on, show cursor, leave alternate screen
static const char* const LEAVE_SEQUENCE_PTR = "\x1b[?1006l\x1b[?1000l\x1b[0m\x1b[?7h\x1b[?25h\x1b[?1049l";

// Time in milliseconds to wait for the rest of an escape sequence after a lone ESC byte
static const int ESCAPE_WAIT_MS = 30;

// Maximum length of an incomplete escape sequence before it is discarded
static const std::size_t MAX_PENDING_SEQUENCE = 64;

// Escape byte value
static const unsigned char ESCAPE_BYTE = 0x1b;

/*
 * Creates an inactive terminal object.
 */
Terminal::Terminal() : started(false)
{
    std::memset(&original_termios, 0, sizeof(original_termios));
}

/*
 * Restores the terminal if it is still active.
 */
Terminal::~Terminal()
{
    stop();
}

/*
 * Switches the terminal into raw mode and activates the alternate screen.
 *
 * Returns:
 * - true when the terminal is ready, false when it could not be configured.
 */
bool Terminal::start()
{
    if (started)
    {
        return true;
    }

    if (tcgetattr(STDIN_FILENO, &original_termios) != 0)
    {
        return false;
    }

    struct termios raw_termios = original_termios;
    raw_termios.c_iflag &= ~(IXON | ICRNL | BRKINT | INPCK | ISTRIP);
    raw_termios.c_lflag &= ~(ICANON | ECHO | IEXTEN);
    raw_termios.c_cc[VMIN] = 0;
    raw_termios.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw_termios) != 0)
    {
        return false;
    }

    started = true;
    write_text(ENTER_SEQUENCE_PTR);

    return true;
}

/*
 * Restores the original terminal attributes and returns to the OS screen.
 */
void Terminal::stop()
{
    if (!started)
    {
        return;
    }

    write_text(LEAVE_SEQUENCE_PTR);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
    started = false;
}

/*
 * Reads the current terminal size.
 *
 * Parameters:
 * - width: Receives the number of columns.
 * - height: Receives the number of rows.
 */
void Terminal::get_size(int& width, int& height) const
{
    struct winsize size;
    std::memset(&size, 0, sizeof(size));

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0 && size.ws_row > 0)
    {
        width = size.ws_col;
        height = size.ws_row;

        return;
    }

    width = 80;
    height = 24;
}

/*
 * Writes raw text to the terminal, retrying on partial writes and interrupts.
 *
 * Parameters:
 * - text: Bytes to write to standard output.
 */
void Terminal::write_text(const std::string& text) const
{
    const char* data_ptr = text.data();
    std::size_t remaining = text.size();

    while (remaining > 0)
    {
        const ssize_t written = write(STDOUT_FILENO, data_ptr, remaining);

        if (written < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return;
        }

        data_ptr += written;
        remaining -= static_cast<std::size_t>(written);
    }
}

/*
 * Waits until input is available on standard input or the timeout expires.
 *
 * Parameters:
 * - timeout_ms: Maximum waiting time in milliseconds.
 *
 * Returns:
 * - true when input is available, false on timeout or interrupt (e.g. a signal).
 */
bool Terminal::wait_for_input(int timeout_ms) const
{
    struct pollfd descriptor;
    descriptor.fd = STDIN_FILENO;
    descriptor.events = POLLIN;
    descriptor.revents = 0;

    const int result = poll(&descriptor, 1, timeout_ms);

    return result > 0 && (descriptor.revents & POLLIN) != 0;
}

/*
 * Appends all immediately available input bytes to the pending buffer.
 */
void Terminal::read_available()
{
    char buffer[256];

    while (true)
    {
        const ssize_t count = read(STDIN_FILENO, buffer, sizeof(buffer));

        if (count <= 0)
        {
            break;
        }

        pending_input.append(buffer, static_cast<std::size_t>(count));
    }
}

/*
 * Reads and decodes all currently available input events.
 *
 * Returns:
 * - List of decoded events (possibly empty).
 */
std::vector<InputEvent> Terminal::read_events()
{
    std::vector<InputEvent> events;
    read_available();

    if (pending_input.size() == 1 && static_cast<unsigned char>(pending_input[0]) == ESCAPE_BYTE)
    {
        if (wait_for_input(ESCAPE_WAIT_MS))
        {
            read_available();
        }
    }

    std::size_t position = 0;

    while (position < pending_input.size())
    {
        InputEvent event;
        const std::size_t consumed = parse_event(position, event);

        if (consumed == 0)
        {
            if (pending_input.size() - position > MAX_PENDING_SEQUENCE)
            {
                position = pending_input.size();
            }

            break;
        }

        position += consumed;

        if (event.key != KeyCode::NONE && event.key != KeyCode::OTHER)
        {
            events.push_back(event);
        }
    }

    pending_input.erase(0, position);

    return events;
}

/*
 * Decodes one input event from the pending buffer.
 *
 * Parameters:
 * - position: Index of the first undecoded byte.
 * - event: Receives the decoded event.
 *
 * Returns:
 * - Number of consumed bytes, or 0 when the sequence is not complete yet.
 */
std::size_t Terminal::parse_event(std::size_t position, InputEvent& event) const
{
    event.key = KeyCode::OTHER;
    event.mouse_x = -1;
    event.mouse_y = -1;

    const std::size_t available = pending_input.size() - position;
    const unsigned char first = static_cast<unsigned char>(pending_input[position]);

    if (first != ESCAPE_BYTE)
    {
        switch (first)
        {
            case ' ':
                event.key = KeyCode::SPACE;
                break;

            case 127:
            case 8:
                event.key = KeyCode::BACKSPACE;
                break;

            case '\r':
            case '\n':
                event.key = KeyCode::ENTER;
                break;

            default:
                event.key = KeyCode::OTHER;
                break;
        }

        return 1;
    }

    if (available == 1)
    {
        event.key = KeyCode::ESCAPE;

        return 1;
    }

    const char second = pending_input[position + 1];

    if (second == 'O')
    {
        if (available < 3)
        {
            return 0;
        }

        return 3;
    }

    if (second != '[')
    {
        event.key = KeyCode::ESCAPE;

        return 1;
    }

    std::size_t index = position + 2;

    while (index < pending_input.size())
    {
        const unsigned char current = static_cast<unsigned char>(pending_input[index]);

        if (current >= 0x40 && current <= 0x7e)
        {
            break;
        }

        index++;
    }

    if (index >= pending_input.size())
    {
        return 0;
    }

    const char final_char = pending_input[index];
    const std::string parameters = pending_input.substr(position + 2, index - position - 2);
    std::size_t consumed = index - position + 1;

    if (final_char == '~')
    {
        const int code = std::atoi(parameters.c_str());

        if (code == 3)
        {
            event.key = KeyCode::DELETE;
        }
        else if (code == 19)
        {
            event.key = KeyCode::F8;
        }
        else if (code == 20)
        {
            event.key = KeyCode::F9;
        }
        else if (code == 21)
        {
            event.key = KeyCode::F10;
        }

        return consumed;
    }

    if ((final_char == 'M' || final_char == 'm') && !parameters.empty() && parameters[0] == '<')
    {
        int button = 0;
        int column = 0;
        int row = 0;

        if (std::sscanf(parameters.c_str(), "<%d;%d;%d", &button, &column, &row) == 3)
        {
            if (final_char == 'M' && button == 0)
            {
                event.key = KeyCode::MOUSE_CLICK;
                event.mouse_x = column - 1;
                event.mouse_y = row - 1;
            }
        }

        return consumed;
    }

    if (final_char == 'M' && parameters.empty())
    {
        if (pending_input.size() < index + 4)
        {
            return 0;
        }

        const int button = static_cast<unsigned char>(pending_input[index + 1]) - 32;

        if ((button & 3) == 0 && (button & 64) == 0)
        {
            event.key = KeyCode::MOUSE_CLICK;
            event.mouse_x = static_cast<unsigned char>(pending_input[index + 2]) - 33;
            event.mouse_y = static_cast<unsigned char>(pending_input[index + 3]) - 33;
        }

        consumed += 3;
    }

    return consumed;
}
