// Large block font implementation
#include "big_font.h"

// Number of glyphs in the font (digits 0-9 and colon)
#define BIG_FONT_GLYPH_COUNT 11

// Index of the colon glyph in the pattern table
#define BIG_FONT_COLON_INDEX 10

// Pixel patterns of the glyphs; '#' is a lit pixel, ' ' is an empty pixel
static const char* const GLYPH_PATTERNS[BIG_FONT_GLYPH_COUNT][BIG_FONT_ROWS] =
{
    { "###", "# #", "# #", "# #", "###" },
    { "  #", "  #", "  #", "  #", "  #" },
    { "###", "  #", "###", "#  ", "###" },
    { "###", "  #", "###", "  #", "###" },
    { "# #", "# #", "###", "  #", "  #" },
    { "###", "#  ", "###", "  #", "###" },
    { "###", "#  ", "###", "# #", "###" },
    { "###", "  #", "  #", "  #", "  #" },
    { "###", "# #", "###", "# #", "###" },
    { "###", "# #", "###", "  #", "###" },
    { " ", "#", " ", "#", " " }
};

/*
 * Finds the pattern index of a character.
 *
 * Parameters:
 * - character: Character to look up.
 *
 * Returns:
 * - Index into GLYPH_PATTERNS, or -1 when the character is not supported.
 */
static int glyph_index(char character)
{
    if (character >= '0' && character <= '9')
    {
        return character - '0';
    }

    if (character == ':')
    {
        return BIG_FONT_COLON_INDEX;
    }

    return -1;
}

/*
 * Returns the width of a glyph in font pixels.
 *
 * Parameters:
 * - index: Index into GLYPH_PATTERNS.
 *
 * Returns:
 * - Number of pixel columns of the glyph.
 */
static int glyph_pixel_columns(int index)
{
    const std::string first_row = GLYPH_PATTERNS[index][0];

    return static_cast<int>(first_row.size());
}

/*
 * Calculates the width of text drawn with the big font.
 *
 * Parameters:
 * - text: Text to measure (digits and colons).
 * - pixel_width: Number of columns per font pixel.
 *
 * Returns:
 * - Width in columns, including one pixel gap between glyphs.
 */
int big_font_width(const std::string& text, int pixel_width)
{
    int pixels = 0;
    int glyphs = 0;

    for (const char character : text)
    {
        const int index = glyph_index(character);

        if (index < 0)
        {
            continue;
        }

        pixels += glyph_pixel_columns(index);
        glyphs++;
    }

    if (glyphs > 1)
    {
        pixels += glyphs - 1;
    }

    return pixels * pixel_width;
}

/*
 * Calculates the height of text drawn with the big font.
 *
 * Parameters:
 * - pixel_height: Number of rows per font pixel.
 *
 * Returns:
 * - Height in rows.
 */
int big_font_height(int pixel_height)
{
    return BIG_FONT_ROWS * pixel_height;
}

/*
 * Draws text with the big font.
 *
 * Parameters:
 * - screen: Target screen buffer.
 * - x: Left column.
 * - y: Top row.
 * - text: Text to draw (digits and colons; other characters are skipped).
 * - pixel_width: Number of columns per font pixel.
 * - pixel_height: Number of rows per font pixel.
 * - style: Style of lit pixels.
 */
void big_font_draw(Screen& screen, int x, int y, const std::string& text, int pixel_width, int pixel_height, Style style)
{
    int cursor_x = x;

    for (const char character : text)
    {
        const int index = glyph_index(character);

        if (index < 0)
        {
            continue;
        }

        const int columns = glyph_pixel_columns(index);

        for (int row = 0; row < BIG_FONT_ROWS; row++)
        {
            const char* row_pattern_ptr = GLYPH_PATTERNS[index][row];

            for (int column = 0; column < columns; column++)
            {
                if (row_pattern_ptr[column] == '#')
                {
                    screen.fill(cursor_x + column * pixel_width, y + row * pixel_height, pixel_width, pixel_height, " ", style);
                }
            }
        }

        cursor_x += (columns + 1) * pixel_width;
    }
}
