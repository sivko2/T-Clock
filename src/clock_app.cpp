// Main T-Clock application implementation
#include "clock_app.h"

#include <algorithm>
#include <clocale>
#include <csignal>
#include <cstring>
#include <langinfo.h>
#include <time.h>

#include "big_font.h"
#include "version.h"

// Set by the SIGWINCH handler when the terminal was resized
static volatile sig_atomic_t g_resize_pending = 0;

// Set by SIGINT, SIGTERM and SIGHUP handlers when the application must exit
static volatile sig_atomic_t g_quit_pending = 0;

// Minimum terminal width needed to draw the user interface
static const int MIN_WIDTH = 32;

// Minimum terminal height needed to draw the user interface
static const int MIN_HEIGHT = 8;

// Number of rows used by one row of captured times (label, value and spacing)
static const int TIME_ROW_HEIGHT = 3;

// Extra columns added to the widest label or value to separate time columns
static const int TIME_CELL_PADDING = 4;

// Sample value used to measure the width of a captured time
static const char* const TIME_SAMPLE_PTR = "00:00:00";

// Text of the dialog button
static const char* const CLOSE_BUTTON_TEXT_PTR = "[ CLOSE ]";

// One shortcut shown on the bottom border
struct Shortcut
{
    // Key name
    const char* key_ptr;
    // Action description
    const char* text_ptr;
};

// Shortcuts shown on the bottom border
static const Shortcut SHORTCUTS[] =
{
    { "F8", "About" },
    { "F9", "Help" },
    { "F10", "Exit" },
    { "SPACE", "Capture" },
    { "BACKSPACE", "Delete" },
    { "DEL", "Reset" }
};

// Number of entries in SHORTCUTS
static const int SHORTCUT_COUNT = static_cast<int>(sizeof(SHORTCUTS) / sizeof(SHORTCUTS[0]));

/*
 * Handles the terminal resize signal.
 *
 * Parameters:
 * - signal_number: Received signal (unused).
 */
static void on_resize_signal(int signal_number)
{
    (void)signal_number;
    g_resize_pending = 1;
}

/*
 * Handles termination signals by requesting a clean exit.
 *
 * Parameters:
 * - signal_number: Received signal (unused).
 */
static void on_quit_signal(int signal_number)
{
    (void)signal_number;
    g_quit_pending = 1;
}

/*
 * Installs a signal handler without SA_RESTART so poll() is interrupted.
 *
 * Parameters:
 * - signal_number: Signal to handle.
 * - handler_ptr: Handler function.
 */
static void install_signal(int signal_number, void (*handler_ptr)(int))
{
    struct sigaction action;
    std::memset(&action, 0, sizeof(action));
    action.sa_handler = handler_ptr;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    sigaction(signal_number, &action, nullptr);
}

/*
 * Detects whether the current locale uses UTF-8.
 *
 * Returns:
 * - true when UTF-8 characters can be printed.
 */
static bool locale_is_utf8()
{
    const char* codeset_ptr = nl_langinfo(CODESET);

    if (codeset_ptr == nullptr)
    {
        return false;
    }

    return std::strcmp(codeset_ptr, "UTF-8") == 0 || std::strcmp(codeset_ptr, "utf8") == 0;
}

/*
 * Reads the current local time.
 *
 * Parameters:
 * - milliseconds: Receives milliseconds elapsed in the current second.
 *
 * Returns:
 * - Broken down local time.
 */
static std::tm get_local_time(int& milliseconds)
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    milliseconds = static_cast<int>(now.tv_nsec / 1000000);

    std::tm local_time;
    std::memset(&local_time, 0, sizeof(local_time));
    localtime_r(&now.tv_sec, &local_time);

    return local_time;
}

/*
 * Formats a time value.
 *
 * Parameters:
 * - local_time: Time to format.
 * - format_ptr: strftime format string.
 *
 * Returns:
 * - Formatted text.
 */
static std::string format_time(const std::tm& local_time, const char* format_ptr)
{
    char buffer[64];

    if (std::strftime(buffer, sizeof(buffer), format_ptr, &local_time) == 0)
    {
        return std::string();
    }

    return std::string(buffer);
}

/*
 * Creates the application.
 *
 * Parameters:
 * - time_labels: Labels shown above the captured times.
 */
ClockApp::ClockApp(const std::vector<std::string>& time_labels)
    : labels(time_labels),
      dialog(DialogMode::NONE),
      running(true),
      needs_redraw(true),
      button_x(-1),
      button_y(-1),
      button_width(0)
{
    if (locale_is_utf8())
    {
        box = BoxChars{ "─", "│", "┌", "┐", "└", "┘", "©" };
    }
    else
    {
        box = BoxChars{ "-", "|", "+", "+", "+", "+", "(c)" };
    }
}

/*
 * Runs the main loop until the user exits.
 *
 * Returns:
 * - Process exit code (0 on success, 1 when the terminal could not be prepared).
 */
int ClockApp::run()
{
    install_signal(SIGWINCH, on_resize_signal);
    install_signal(SIGINT, on_quit_signal);
    install_signal(SIGTERM, on_quit_signal);
    install_signal(SIGHUP, on_quit_signal);

    if (!terminal.start())
    {
        return 1;
    }

    std::time_t last_drawn_second = 0;

    while (running)
    {
        if (g_quit_pending)
        {
            break;
        }

        if (g_resize_pending)
        {
            g_resize_pending = 0;
            terminal.write_text("\x1b[0m\x1b[2J");
            needs_redraw = true;
        }

        const std::time_t current_second = std::time(nullptr);

        if (current_second != last_drawn_second)
        {
            needs_redraw = true;
        }

        if (needs_redraw)
        {
            draw();
            last_drawn_second = current_second;
            needs_redraw = false;
        }

        int milliseconds = 0;
        get_local_time(milliseconds);
        const int timeout_ms = std::max(10, 1000 - milliseconds + 5);

        if (terminal.wait_for_input(timeout_ms))
        {
            const std::vector<InputEvent> events = terminal.read_events();

            for (const InputEvent& event : events)
            {
                handle_event(event);

                if (!running)
                {
                    break;
                }
            }
        }
    }

    terminal.stop();

    return 0;
}

/*
 * Handles one input event.
 *
 * Parameters:
 * - event: Decoded input event.
 */
void ClockApp::handle_event(const InputEvent& event)
{
    switch (event.key)
    {
        case KeyCode::F10:
            running = false;
            break;

        case KeyCode::F8:
            dialog = DialogMode::ABOUT;
            break;

        case KeyCode::F9:
            dialog = DialogMode::HELP;
            break;

        case KeyCode::SPACE:
            if (dialog != DialogMode::NONE)
            {
                dialog = DialogMode::NONE;
            }
            else
            {
                capture_time();
            }

            break;

        case KeyCode::BACKSPACE:
            if (dialog == DialogMode::NONE)
            {
                delete_time();
            }

            break;

        case KeyCode::DELETE:
            if (dialog == DialogMode::NONE)
            {
                reset_times();
            }

            break;

        case KeyCode::ENTER:
        case KeyCode::ESCAPE:
            dialog = DialogMode::NONE;
            break;

        case KeyCode::MOUSE_CLICK:
            if (dialog != DialogMode::NONE && event.mouse_y == button_y && event.mouse_x >= button_x && event.mouse_x < button_x + button_width)
            {
                dialog = DialogMode::NONE;
            }

            break;

        default:
            return;
    }

    needs_redraw = true;
}

/*
 * Appends the current time to the captured times. The number of captured
 * times is not limited.
 */
void ClockApp::capture_time()
{
    int milliseconds = 0;
    const std::tm local_time = get_local_time(milliseconds);
    captured_times.push_back(format_time(local_time, "%H:%M:%S"));
}

/*
 * Removes the most recently captured time.
 */
void ClockApp::delete_time()
{
    if (captured_times.empty())
    {
        return;
    }

    captured_times.pop_back();
}

/*
 * Removes all captured times.
 */
void ClockApp::reset_times()
{
    captured_times.clear();
}

/*
 * Returns the label of a captured time. Slots without a label from the
 * command line, or with an empty one, are named "Time n".
 *
 * Parameters:
 * - slot: Zero based index of the captured time.
 *
 * Returns:
 * - Label text.
 */
std::string ClockApp::get_label(int slot) const
{
    const std::size_t index = static_cast<std::size_t>(slot);

    if (index < labels.size() && !labels[index].empty())
    {
        return labels[index];
    }

    return "Time " + std::to_string(slot + 1);
}

/*
 * Redraws the whole screen and sends it to the terminal.
 */
void ClockApp::draw()
{
    int width = 0;
    int height = 0;
    terminal.get_size(width, height);
    screen.resize(width, height);
    button_x = -1;
    button_y = -1;
    button_width = 0;

    int milliseconds = 0;
    const std::tm local_time = get_local_time(milliseconds);

    if (width < MIN_WIDTH || height < MIN_HEIGHT)
    {
        const int middle = height / 2;
        screen.put_text_centered(0, middle - 1, width, format_time(local_time, "%H:%M:%S"), Style::CLOCK_TEXT);
        screen.put_text_centered(0, middle + 1, width, "Terminal too small", Style::WARNING);
        terminal.write_text(screen.render());

        return;
    }

    screen.draw_box(0, 0, width, height, box, Style::BORDER);
    draw_top_border(width, local_time);
    draw_shortcuts(width, height);
    draw_clock_area(width, height, local_time);

    if (dialog == DialogMode::ABOUT)
    {
        std::vector<std::string> lines;
        lines.push_back(TCLOCK_APP_NAME);
        lines.push_back("");
        lines.push_back("Version " + get_version_string());
        lines.push_back("");
        lines.push_back("Copyright " + box.copyright + " " + TCLOCK_COPYRIGHT);
        draw_dialog("About", lines, true);
    }
    else if (dialog == DialogMode::HELP)
    {
        std::vector<std::string> lines;
        lines.push_back("Keys:");
        lines.push_back("  F8          Show About dialog");
        lines.push_back("  F9          Show this Help dialog");
        lines.push_back("  F10         Exit immediately");
        lines.push_back("  SPACE       Capture the current time (no limit)");
        lines.push_back("  BACKSPACE   Delete the last captured time");
        lines.push_back("  DEL         Reset all captured times");
        lines.push_back("  ENTER/ESC   Close dialog");
        lines.push_back("");
        lines.push_back("Arguments:");
        lines.push_back("  --labels <LABEL1>,<LABEL2>,...,<LABELn>");
        lines.push_back("              Labels for the captured times; times");
        lines.push_back("              beyond the last label are named");
        lines.push_back("              Time n+1, Time n+2, ...");
        lines.push_back("");
        lines.push_back("Captured times:");
        lines.push_back("  Labels from --labels are shown from the start.");
        lines.push_back("  A Time n label appears only after SPACE");
        lines.push_back("  captures time n.");
        draw_dialog("Help", lines, false);
    }

    terminal.write_text(screen.render());
}

/*
 * Draws the application title and the current date on the top border.
 *
 * Parameters:
 * - width: Screen width in columns.
 * - local_time: Current local time.
 */
void ClockApp::draw_top_border(int width, const std::tm& local_time)
{
    const std::string title = std::string(" ") + TCLOCK_APP_NAME + " ";
    screen.put_text(2, 0, title, Style::TITLE);

    const std::string date = " " + format_time(local_time, "%Y-%m-%d") + " ";
    const int date_x = width - 2 - Screen::text_width(date);

    if (date_x > 2 + Screen::text_width(title))
    {
        screen.put_text(date_x, 0, date, Style::DATE);
    }
}

/*
 * Draws the shortcuts on the bottom border. When the screen is too narrow,
 * only key names are shown.
 *
 * Parameters:
 * - width: Screen width in columns.
 * - height: Screen height in rows.
 */
void ClockApp::draw_shortcuts(int width, int height)
{
    const int available = width - 4;
    int full_width = 0;
    int short_width = 0;

    for (int index = 0; index < SHORTCUT_COUNT; index++)
    {
        const int key_width = Screen::text_width(SHORTCUTS[index].key_ptr) + 2;
        full_width += key_width + Screen::text_width(SHORTCUTS[index].text_ptr) + 2;
        short_width += key_width + 1;
    }

    const bool show_text = full_width <= available;
    const int total_width = show_text ? full_width : short_width;

    if (total_width > available)
    {
        return;
    }

    int x = (width - total_width) / 2;
    const int y = height - 1;

    for (int index = 0; index < SHORTCUT_COUNT; index++)
    {
        x += screen.put_text(x, y, std::string(" ") + SHORTCUTS[index].key_ptr + " ", Style::KEY);

        if (show_text)
        {
            x += screen.put_text(x, y, std::string(" ") + SHORTCUTS[index].text_ptr + " ", Style::KEY_TEXT);
        }
        else
        {
            x += screen.put_text(x, y, " ", Style::KEY_TEXT);
        }
    }
}

/*
 * Draws the large clock and the captured times below it. Captured times are
 * laid out in a grid; when not all rows fit, the newest rows are shown and the
 * number of hidden earlier times is displayed above them. The clock is scaled
 * to the largest size that fits the remaining space.
 *
 * Parameters:
 * - width: Screen width in columns.
 * - height: Screen height in rows.
 * - local_time: Current local time.
 */
void ClockApp::draw_clock_area(int width, int height, const std::tm& local_time)
{
    const std::string clock_text = format_time(local_time, "%H:%M:%S");
    const int inner_width = width - 2;
    const int inner_height = height - 2;
    const int available_width = inner_width - 4;

    // Show all labelled slots and all captured times; unlabelled slots appear only once captured
    const int slot_count = static_cast<int>(std::max(labels.size(), captured_times.size()));
    int cell_width = Screen::text_width(TIME_SAMPLE_PTR);

    for (int slot = 0; slot < slot_count; slot++)
    {
        cell_width = std::max(cell_width, Screen::text_width(get_label(slot)));
    }

    cell_width = std::min(cell_width + TIME_CELL_PADDING, inner_width);
    const int columns = std::max(1, std::min(slot_count, inner_width / cell_width));
    const int total_rows = (slot_count + columns - 1) / columns;
    const int clock_reserve = inner_height >= BIG_FONT_ROWS + 1 + TIME_ROW_HEIGHT ? BIG_FONT_ROWS + 1 : 1;
    const int visible_rows = std::max(1, std::min(total_rows, (inner_height - clock_reserve) / TIME_ROW_HEIGHT));
    const int first_row = std::max(0, total_rows - visible_rows);
    const int times_height = visible_rows * TIME_ROW_HEIGHT - 1;
    const int available_height = inner_height - times_height - 2;

    int pixel_width = 0;
    int pixel_height = 0;

    for (int candidate = available_height / BIG_FONT_ROWS; candidate >= 1; candidate--)
    {
        if (big_font_width(clock_text, candidate * 2) <= available_width)
        {
            pixel_width = candidate * 2;
            pixel_height = candidate;
            break;
        }
    }

    if (pixel_height == 0 && available_height >= BIG_FONT_ROWS && big_font_width(clock_text, 1) <= available_width)
    {
        pixel_width = 1;
        pixel_height = 1;
    }

    const bool big_clock = pixel_height > 0;
    const int clock_height = big_clock ? big_font_height(pixel_height) : 1;
    const int clock_width = big_clock ? big_font_width(clock_text, pixel_width) : Screen::text_width(clock_text);
    const int free_rows = inner_height - clock_height - times_height;
    const int gap = std::max(1, std::min(big_clock ? pixel_height + 1 : 1, free_rows));
    const int group_height = clock_height + gap + times_height;
    const int top = 1 + std::max(0, (inner_height - group_height) / 2);
    const int clock_x = 1 + (inner_width - clock_width) / 2;

    if (big_clock)
    {
        big_font_draw(screen, clock_x, top, clock_text, pixel_width, pixel_height, Style::CLOCK_PIXEL);
    }
    else
    {
        screen.put_text(clock_x, top, clock_text, Style::CLOCK_TEXT);
    }

    const int label_y = top + clock_height + gap;

    if (first_row > 0)
    {
        const std::string hidden = "... " + std::to_string(first_row * columns) + " earlier";
        screen.put_text_centered(1, label_y - 1, inner_width, hidden, Style::LABEL);
    }

    const int column_width = inner_width / columns;

    for (int row = 0; row < visible_rows; row++)
    {
        const int y = label_y + row * TIME_ROW_HEIGHT;

        for (int column = 0; column < columns; column++)
        {
            const int slot = (first_row + row) * columns + column;

            if (slot >= slot_count)
            {
                break;
            }

            const int column_x = 1 + column * column_width;
            const int span = column == columns - 1 ? inner_width - column * column_width : column_width;
            const std::size_t index = static_cast<std::size_t>(slot);
            const std::string value = index < captured_times.size() ? captured_times[index] : std::string();
            screen.put_text_centered(column_x + 1, y, span - 2, get_label(slot), Style::LABEL);
            screen.put_text_centered(column_x + 1, y + 1, span - 2, value, Style::TIME);
        }
    }
}

/*
 * Draws a centered dialog with a title, text lines and a CLOSE button.
 * Lines that do not fit the screen are cut off.
 *
 * Parameters:
 * - title: Title shown on the top frame.
 * - lines: Text lines of the dialog body.
 * - center_lines: true to center each line, false to align lines left.
 */
void ClockApp::draw_dialog(const std::string& title, const std::vector<std::string>& lines, bool center_lines)
{
    const int width = screen.get_width();
    const int height = screen.get_height();
    int content_width = std::max(Screen::text_width(title) + 4, Screen::text_width(CLOSE_BUTTON_TEXT_PTR));

    for (const std::string& line : lines)
    {
        content_width = std::max(content_width, Screen::text_width(line));
    }

    const int dialog_width = std::min(content_width + 6, width - 2);
    const int dialog_height = std::min(static_cast<int>(lines.size()) + 5, height - 2);
    const int dialog_x = (width - dialog_width) / 2;
    const int dialog_y = (height - dialog_height) / 2;
    const int text_x = dialog_x + 3;
    const int text_width = dialog_width - 6;

    screen.fill(dialog_x, dialog_y, dialog_width, dialog_height, " ", Style::DIALOG);
    screen.draw_box(dialog_x, dialog_y, dialog_width, dialog_height, box, Style::DIALOG_BORDER);
    screen.put_text_centered(dialog_x, dialog_y, dialog_width, " " + title + " ", Style::DIALOG_TITLE);

    const int max_lines = dialog_height - 5;

    for (int index = 0; index < static_cast<int>(lines.size()) && index < max_lines; index++)
    {
        const std::string& line = lines[static_cast<std::size_t>(index)];
        const Style style = (index == 0 && center_lines) ? Style::DIALOG_ACCENT : Style::DIALOG;

        if (center_lines)
        {
            screen.put_text_centered(text_x, dialog_y + 2 + index, text_width, line, style);
        }
        else
        {
            screen.put_text(text_x, dialog_y + 2 + index, Screen::truncate_text(line, text_width), style);
        }
    }

    button_width = Screen::text_width(CLOSE_BUTTON_TEXT_PTR);
    button_x = dialog_x + (dialog_width - button_width) / 2;
    button_y = dialog_y + dialog_height - 2;
    screen.put_text(button_x, button_y, CLOSE_BUTTON_TEXT_PTR, Style::BUTTON);
}
