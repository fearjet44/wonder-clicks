#pragma once

#include "raylib.h"

// Loads a chunky bold system font once (DejaVu / Liberation / Noto / Cascadia on
// Omarchy) so letters can be drawn at 300px without looking like a bitmap.
// Falls back to raylib's built-in font if nothing suitable exists.
void loadBigFont();
void unloadBigFont();
const Font& bigFont();
bool bigFontIsFallback();
