#!/bin/bash
# start.sh – starts the ibyt compiler (double-click friendly)
cd "$(dirname "$(readlink -f "$0")")" || exit 1

# Not in a terminal (double-click)? Open one and run this script again.
if [ ! -t 1 ]; then
    for t in x-terminal-emulator gnome-terminal konsole xfce4-terminal mate-terminal lxterminal xterm; do
        if command -v "$t" >/dev/null 2>&1; then
            case "$t" in
                gnome-terminal|xfce4-terminal|mate-terminal) exec "$t" -- "$0" ;;
                *) exec "$t" -e "$0" ;;
            esac
        fi
    done
    exit 1
fi

chmod +x ./ibytCompiler 2>/dev/null
./ibytCompiler
echo
read -r -p "Press Enter to close..."
