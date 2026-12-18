// Off-screen character buffer implementation
#include "screen.h"

#include <cstddef>

/*
 * Splits UTF-8 text into individual characters.
 *
 * Parameters:
 * - text: UTF-8 encoded text.
 *
 * Returns:
 * - List of characters, each one stored as its UTF-8 byte sequence.
 */
static std::vector<std::string> split_utf8(const std::string& text)
{
    std::vector<std::string> glyphs;
    std::size_t index = 0;

    while (index < text.size())
    {
        std::size_t length = 1;
        const unsigned char lead = static_cast<unsigned char>(text[index]);

        if ((lead & 0xE0) == 0xC0)
        {
            length = 2;
        }
        else if ((lead & 0xF0) == 0xE0)
        {
            length = 3;
        }
        else if ((lead & 0xF8) == 0xF0)
        {
            length = 4;
        }

        if (index + length > text.size())
        {
            length = text.size() - index;
        }

        std::string glyph = text.substr(index, length);

        if (length == 1 && (lead < 0x20 || lead == 0x7f))
        {
            glyph = "?";
        }

        glyphs.push_back(glyph);
        index += length;
    }

    return glyphs;
}

/*
 * Returns the SGR escape sequence for a style.
 *
 * Parameters:
 * - style: Style to convert.
 *
 * Returns:
 * - Escape sequence that selects the colors and attributes of the style.
 */
static const char* style_sequence(Style style)
{
    switch (style)
    {
        case Style::NORMAL:
            return "\x1b[0m";

        case Style::BORDER:
            return "\x1b[0;36m";

        case Style::TITLE:
            return "\x1b[0;1;96m";

        case Style::DATE:
            return "\x1b[0;37m";

        case Style::CLOCK_PIXEL:
            return "\x1b[0;42;102m";

        case Style::CLOCK_TEXT:
            return "\x1b[0;1;92m";

        case Style::LABEL:
            return "\x1b[0;1;93m";

        case Style::TIME:
            return "\x1b[0;1;97m";

        case Style::KEY:
            return "\x1b[0;30;46m";

        case Style::KEY_TEXT:
            return "\x1b[0;37m";

        case Style::DIALOG:
            return "\x1b[0;97;44m";

        case Style::DIALOG_BORDER:
            return "\x1b[0;1;96;44m";

        case Style::DIALOG_TITLE:
            return "\x1b[0;1;93;44m";

        case Style::DIALOG_ACCENT:
            return "\x1b[0;1;96;44m";

        case Style::BUTTON:
            return "\x1b[0;1;30;46m";

        case Style::WARNING:
            return "\x1b[0;1;91m";
    }

    return "\x1b[0m";
}

/*
 * Creates an empty screen.
 */
Screen::Screen() : width(0), height(0)
{
}

/*
 * Changes the size of the buffer and clears it.
 *
 * Parameters:
 * - new_width: New width in columns.
 * - new_height: New height in rows.
 */
void Screen::resize(int new_width, int new_height)
{
    width = new_width > 0 ? new_width : 0;
    height = new_height > 0 ? new_height : 0;
    cells.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), Cell{" ", Style::NORMAL});
}

/*
 * Fills the whole buffer with blank cells in the normal style.
 */
void Screen::clear()
{
    for (Cell& cell : cells)
    {
        cell.glyph = " ";
        cell.style = Style::NORMAL;
    }
}

/*
 * Returns the width of the screen.
 *
 * Returns:
 * - Width in columns.
 */
int Screen::get_width() const
{
    return width;
}

/*
 * Returns the height of the screen.
 *
 * Returns:
 * - Height in rows.
 */
int Screen::get_height() const
{
    return height;
}

/*
 * Sets a single cell. Positions outside the screen are ignored.
 *
 * Parameters:
 * - x: Column (zero based).
 * - y: Row (zero based).
 * - glyph: UTF-8 encoded character.
 * - style: Style of the cell.
 */
void Screen::put_glyph(int x, int y, const std::string& glyph, Style style)
{
    if (x < 0 || y < 0 || x >= width || y >= height)
    {
        return;
    }

    Cell& cell = cells[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)];
    cell.glyph = glyph;
    cell.style = style;
}

/*
 * Writes text starting at the given position. Text outside the screen is clipped.
 *
 * Parameters:
 * - x: Starting column (zero based).
 * - y: Row (zero based).
 * - text: UTF-8 encoded text.
 * - style: Style of the written cells.
 *
 * Returns:
 * - Number of columns the text occupies.
 */
int Screen::put_text(int x, int y, const std::string& text, Style style)
{
    const std::vector<std::string> glyphs = split_utf8(text);
    int column = x;

    for (const std::string& glyph : glyphs)
    {
        put_glyph(column, y, glyph, style);
        column++;
    }

    return static_cast<int>(glyphs.size());
}

/*
 * Writes text centered inside a horizontal span. The text is truncated to fit.
 *
 * Parameters:
 * - x: First column of the span.
 * - y: Row (zero based).
 * - span: Width of the span in columns.
 * - text: UTF-8 encoded text.
 * - style: Style of the written cells.
 */
void Screen::put_text_centered(int x, int y, int span, const std::string& text, Style style)
{
    if (span <= 0)
    {
        return;
    }

    const std::string visible = truncate_text(text, span);
    const int offset = (span - text_width(visible)) / 2;
    put_text(x + offset, y, visible, style);
}

/*
 * Fills a rectangle with one glyph.
 *
 * Parameters:
 * - x: Left column.
 * - y: Top row.
 * - rect_width: Width of the rectangle.
 * - rect_height: Height of the rectangle.
 * - glyph: UTF-8 encoded character.
 * - style: Style of the cells.
 */
void Screen::fill(int x, int y, int rect_width, int rect_height, const std::string& glyph, Style style)
{
    for (int row = y; row < y + rect_height; row++)
    {
        for (int column = x; column < x + rect_width; column++)
        {
            put_glyph(column, row, glyph, style);
        }
    }
}

/*
 * Draws a rectangular frame.
 *
 * Parameters:
 * - x: Left column.
 * - y: Top row.
 * - rect_width: Width of the frame (at least 2).
 * - rect_height: Height of the frame (at least 2).
 * - box: Characters used for the frame.
 * - style: Style of the frame.
 */
void Screen::draw_box(int x, int y, int rect_width, int rect_height, const BoxChars& box, Style style)
{
    if (rect_width < 2 || rect_height < 2)
    {
        return;
    }

    const int right = x + rect_width - 1;
    const int bottom = y + rect_height - 1;

    for (int column = x + 1; column < right; column++)
    {
        put_glyph(column, y, box.horizontal, style);
        put_glyph(column, bottom, box.horizontal, style);
    }

    for (int row = y + 1; row < bottom; row++)
    {
        put_glyph(x, row, box.vertical, style);
        put_glyph(right, row, box.vertical, style);
    }

    put_glyph(x, y, box.top_left, style);
    put_glyph(right, y, box.top_right, style);
    put_glyph(x, bottom, box.bottom_left, style);
    put_glyph(right, bottom, box.bottom_right, style);
}

/*
 * Converts the whole buffer into terminal output.
 *
 * Returns:
 * - Escape sequences and characters that redraw the complete screen.
 */
std::string Screen::render() const
{
    std::string output;
    output.reserve(cells.size() * 4 + static_cast<std::size_t>(height) * 16);
    bool has_style = false;
    Style current_style = Style::NORMAL;

    for (int row = 0; row < height; row++)
    {
        output += "\x1b[";
        output += std::to_string(row + 1);
        output += ";1H";

        for (int column = 0; column < width; column++)
        {
            const Cell& cell = cells[static_cast<std::size_t>(row) * static_cast<std::size_t>(width) + static_cast<std::size_t>(column)];

            if (!has_style || cell.style != current_style)
            {
                output += style_sequence(cell.style);
                current_style = cell.style;
                has_style = true;
            }

            output += cell.glyph;
        }
    }

    output += "\x1b[0m";

    return output;
}

/*
 * Returns the number of columns occupied by UTF-8 text.
 *
 * Parameters:
 * - text: UTF-8 encoded text.
 *
 * Returns:
 * - Number of characters (each character occupies one column).
 */
int Screen::text_width(const std::string& text)
{
    int count = 0;

    for (const char byte : text)
    {
        if ((static_cast<unsigned char>(byte) & 0xC0) != 0x80)
        {
            count++;
        }
    }

    return count;
}

/*
 * Cuts UTF-8 text to the given number of columns.
 *
 * Parameters:
 * - text: UTF-8 encoded text.
 * - max_width: Maximum number of columns.
 *
 * Returns:
 * - Text that is at most max_width columns wide.
 */
std::string Screen::truncate_text(const std::string& text, int max_width)
{
    if (max_width <= 0)
    {
        return std::string();
    }

    const std::vector<std::string> glyphs = split_utf8(text);
    std::string result;
    int count = 0;

    for (const std::string& glyph : glyphs)
    {
        if (count >= max_width)
        {
            break;
        }

        result += glyph;
        count++;
    }

    return result;
}
