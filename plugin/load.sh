#!/bin/sh
# Loads the CDL plugin into the running Hyprland.
# If Hyprland was updated and the plugin refuses to load, rebuilds it and tries again.
dir="$(dirname "$(readlink -f "$0")")"
so="$dir/cdl.so"

hyprctl plugin list 2>/dev/null | grep -q "Plugin CDL" && exit 0
[ -f "$so" ] && hyprctl plugin load "$so" | grep -q "^ok" && exit 0

if make -B -C "$dir" >"$dir/build.log" 2>&1 && hyprctl plugin load "$so" | grep -q "^ok"; then
    notify-send "CDL" "Plugin rebuilt for the new Hyprland and loaded" 2>/dev/null
else
    notify-send -u critical "CDL" "Could not load the plugin, see $dir/build.log" 2>/dev/null
    exit 1
fi
