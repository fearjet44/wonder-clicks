#pragma once

// Call before InitWindow. On a Wayland session this asks GLFW for a native
// Wayland window, which is the only place the Super key can be intercepted.
void preferNativeWayland();

// Ask the compositor to stop handling its own keyboard shortcuts (Super+Q,
// Super+Space, and the rest) while this window is focused, so they arrive
// here instead of leaving the game.
void maintainShortcutInhibit();
void shutdownShortcutInhibit();
