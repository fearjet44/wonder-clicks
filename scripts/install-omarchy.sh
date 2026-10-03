#!/usr/bin/env bash
# Build and install Parade on Omarchy (or any Arch-based system).
#
#   ./scripts/install-omarchy.sh          # system install into /usr/local (asks for sudo)
#   ./scripts/install-omarchy.sh --user   # per-user install into ~/.local, no sudo for the install step
#
# Afterwards "Parade" shows up in the Omarchy launcher (Super + Space) and you
# can also run `parade` from a terminal.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PREFIX="/usr/local"
SUDO="sudo"
if [[ "${1:-}" == "--user" ]]; then
  PREFIX="$HOME/.local"
  SUDO=""
fi

if command -v pacman >/dev/null 2>&1; then
  echo "==> Installing build dependencies with pacman"
  sudo pacman -S --needed --noconfirm raylib cmake gcc make pkgconf
else
  echo "pacman not found: install raylib (>= 5.0), cmake and a C++17 compiler yourself, then re-run." >&2
  echo "(On Debian/Ubuntu the CMake build fetches raylib automatically; you only need cmake, g++ and" >&2
  echo " the X11/Wayland/OpenGL/ALSA -dev packages.)" >&2
fi

echo "==> Configuring"
cmake -S "$ROOT" -B "$ROOT/build" -DCMAKE_BUILD_TYPE=Release

echo "==> Building"
cmake --build "$ROOT/build" -j"$(nproc)"

echo "==> Installing to $PREFIX"
$SUDO cmake --install "$ROOT/build" --prefix "$PREFIX"

DESKTOP="$PREFIX/share/applications/parade.desktop"
if [[ -n "$SUDO" ]]; then
  : # /usr/local/bin is already on PATH
else
  # ~/.local/bin may not be on PATH for the launcher; point Exec at the binary directly.
  sed -i "s|^Exec=.*|Exec=$PREFIX/bin/parade|" "$DESKTOP"
fi

if command -v update-desktop-database >/dev/null 2>&1; then
  $SUDO update-desktop-database "$PREFIX/share/applications" >/dev/null 2>&1 || true
fi

cat <<EOF

Parade is installed.
  Run it:        $PREFIX/bin/parade
  Launcher:      search for "Parade" in the Omarchy launcher (Super + Space)
  Grown-ups:     hold Esc to leave a world or quit, F11 toggles fullscreen, Ctrl+Q quits now

The game asks Hyprland for fullscreen itself. If you prefer to pin that with a
window rule, see packaging/hyprland-parade.conf.
EOF
