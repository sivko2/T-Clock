// Large block font used to draw the main clock
#ifndef TCLOCK_BIG_FONT_H
#define TCLOCK_BIG_FONT_H

#include <string>

#include "screen.h"

// Height of every glyph in font pixels
#define BIG_FONT_ROWS 5

// Returns the width in columns of text drawn with the big font
int big_font_width(const std::string& text, int pixel_width);

// Returns the height in rows of text drawn with the big font
int big_font_height(int pixel_height);

// Draws text with the big font
void big_font_draw(Screen& screen, int x, int y, const std::string& text, int pixel_width, int pixel_height, Style style);

#endif
