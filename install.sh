#!/usr/bin/env bash
# CDL installer: builds the plugin into ~/.local/share/cdl and loads it.
#   ./install.sh             plugin only
#   ./install.sh --recorder  also the gpu-screen-recorder wrapper (needs sudo)
set -euo pipefail

REPO="$(cd "$(dirname "$0")" && pwd)"
DEST="$HOME/.local/share/cdl"

say() { printf '\033[1;36m==>\033[0m %s\n' "$*"; }
die() { printf '\033[1;31mError:\033[0m %s\n' "$*" >&2; exit 1; }

command -v Hyprland >/dev/null || die "Hyprland is not installed"
command -v pkg-config >/dev/null || die "pkg-config is not installed"
pkg-config --exists hyprland || die "Hyprland headers not found (Arch: they come with the hyprland package; Fedora: hyprland-devel)"
command -v "${CXX:-g++}" >/dev/null || die "a C++ compiler (g++) is not installed"

VER="$(pkg-config --modversion hyprland)"
case "$VER" in
    0.57.*) ;;
    *) printf '\033[1;33mWarning:\033[0m CDL was written for Hyprland 0.57.x, you have %s. It may not build or work.\n' "$VER" ;;
esac

say "Building the plugin (Hyprland $VER)"
mkdir -p "$DEST"
cp "$REPO"/plugin/{main.cpp,Makefile,load.sh} "$DEST/"
chmod +x "$DEST/load.sh"
make -B -C "$DEST" >/dev/null

if [ -n "${HYPRLAND_INSTANCE_SIGNATURE:-}" ]; then
    say "Loading it into the running Hyprland"
    "$DEST/load.sh" && hyprctl plugin list | grep -q "Plugin CDL" && say "Loaded"
fi

if [ "${1:-}" = "--recorder" ]; then
    say "Installing the gpu-screen-recorder wrapper to /usr/local/bin (sudo)"
    sudo install -m 755 "$REPO/extras/gpu-screen-recorder" /usr/local/bin/gpu-screen-recorder
    if [ ! -f "$HOME/.config/hypr/xdph.conf" ]; then
        cp "$REPO/extras/xdph.conf" "$HOME/.config/hypr/xdph.conf"
        systemctl --user restart xdg-desktop-portal-hyprland 2>/dev/null || true
    else
        echo "    ~/.config/hypr/xdph.conf already exists, add this to it yourself:"
        sed 's/^/        /' "$REPO/extras/xdph.conf"
    fi
fi

say "Done. Now add the config from config/hyprland.lua to your Hyprland config (see README)."
