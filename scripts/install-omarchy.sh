#!/usr/bin/env bash
# Build the Parade pacman package and install it.
#
#   ./scripts/install-omarchy.sh
#
# The package puts parade on /usr/bin and a desktop entry in
# /usr/share/applications, which is what the Omarchy launcher (Super + Space)
# lists. Raylib is linked into the binary, so the menu entry does not depend
# on the X11-only system raylib package.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT/packaging"

if ! command -v pacman >/dev/null 2>&1; then
  echo "pacman not found. This installer builds an Arch package for Omarchy." >&2
  exit 1
fi

echo "==> Building the parade package"
# --syncdeps installs anything still missing. Skip the sudo round trip when
# the build tools are already there.
if pacman -Q cmake gcc pkgconf wayland wayland-protocols libxkbcommon libglvnd \
    libx11 libxcursor libxext libxi libxinerama libxrandr >/dev/null 2>&1; then
  makepkg -f --noconfirm
else
  makepkg -f --noconfirm --syncdeps
fi

pkg="$(ls -t "$ROOT"/packaging/parade-*.pkg.tar.* 2>/dev/null | grep -v '\.sig$' | head -1)"
if [[ -z "${pkg}" ]]; then
  echo "makepkg finished without a package file." >&2
  exit 1
fi

# An older cmake install dropped a broken binary in /usr/local/bin, and that
# directory is ahead of /usr/bin on PATH. Remove it before the package lands
# so Super+Space starts this build.
if [[ -e /usr/local/bin/parade || -e /usr/local/share/applications/parade.desktop ]]; then
  echo "==> Removing the old /usr/local install"
  sudo rm -f /usr/local/bin/parade /usr/local/share/applications/parade.desktop
fi

echo "==> Installing $pkg"
sudo pacman -U --noconfirm "$pkg"

cat <<EOF

Parade is installed as a pacman package.
  Run it:        parade
  Launcher:      search for "Parade" in the Omarchy launcher (Super + Space)
  Grown-ups:     hold Esc to leave a world or quit, F11 toggles fullscreen, Ctrl+Q quits now
  Super key:     stays inside the game (launcher and close shortcuts included)

The game asks Hyprland for fullscreen itself. If you prefer to pin that with a
window rule, see packaging/hyprland-parade.conf.
EOF
