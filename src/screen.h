// Off-screen character buffer that is rendered to the terminal in one write
#ifndef TCLOCK_SCREEN_H
#define TCLOCK_SCREEN_H

#include <string>
#include <vector>

// Visual styles used when drawing cells
enum class Style
{
    // Default terminal colors
    NORMAL,
    // Main window border
    BORDER,
    // Application title on the top border
    TITLE,
    // Date shown on the top border
    DATE,
    // One pixel of the large clock
    CLOCK_PIXEL,
    // Clock drawn as plain text when the terminal is small
    CLOCK_TEXT,
    // Label above a captured time
    LABEL,
    // Captured time value
    TIME,
    // Shortcut key name on the bottom border
    KEY,
    // Shortcut description on the bottom border
    KEY_TEXT,
    // Dialog background and text
    DIALOG,
    // Dialog frame
    DIALOG_BORDER,
    // Dialog title
    DIALOG_TITLE,
    // Highlighted dialog text
    DIALOG_ACCENT,
    // Dialog button
    BUTTON,
    // Warning message
    WARNING
};

// Characters used to draw frames and symbols
struct BoxChars
{
    // Horizontal line
    std::string horizontal;
    // Vertical line
    std::string vertical;
    // Top left corner
    std::string top_left;
    // Top right corner
    std::string top_right;
    // Bottom left corner
    std::string bottom_left;
    // Bottom right corner
    std::string bottom_right;
    // Copyright sign
    std::string copyright;
};

// One character cell of the screen
struct Cell
{
    // UTF-8 encoded character shown in the cell
    std::string glyph;
    // Style of the cell
    Style style;
};

// Character buffer with drawing helpers
class Screen
{
public:
    // Creates an empty screen
    Screen();

    // Changes the size and clears the buffer
    void resize(int new_width, int new_height);

    // Fills the whole buffer with blank cells
    void clear();

    // Returns the width in columns
    int get_width() const;

    // Returns the height in rows
    int get_height() const;

    // Sets a single cell
    void put_glyph(int x, int y, const std::string& glyph, Style style);

    // Writes text starting at the given position
    int put_text(int x, int y, const std::string& text, Style style);

    // Writes text centered inside a horizontal span
    void put_text_centered(int x, int y, int span, const std::string& text, Style style);

    // Fills a rectangle with one glyph
    void fill(int x, int y, int rect_width, int rect_height, const std::string& glyph, Style style);

    // Draws a rectangular frame
    void draw_box(int x, int y, int rect_width, int rect_height, const BoxChars& box, Style style);

    // Converts the buffer into terminal escape sequences
    std::string render() const;

    // Returns the number of columns occupied by UTF-8 text
    static int text_width(const std::string& text);

    // Cuts UTF-8 text to the given number of columns
    static std::string truncate_text(const std::string& text, int max_width);

private:
    // Width in columns
    int width;
    // Height in rows
    int height;
    // Cells stored row by row
    std::vector<Cell> cells;
};

#endif
