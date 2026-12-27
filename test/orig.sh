#!/bin/sh
# usage: orig.sh OUT SECONDS   with SCR_KEYS and SCR_DUMPS set
D=$(cd "$(dirname "$0")/.." && pwd); mkdir -p "$1/mame"
export SCR_OUT="$1" SDL_VIDEODRIVER=dummy
exec timeout -k 5 110 "${PINESY:-/Applications/Pinesy.app/Contents/MacOS/Pinesy}" -- specpls3 -flop1 "$D/original/Scrabble De-Luxe.dsk" \
    -video none -sound none -nothrottle -skip_gameinfo -seconds_to_run "$2" -cfg_directory "$1/mame" \
    -nvram_directory "$1/mame" -snapshot_directory "$1/mame" -autoboot_delay 0 -autoboot_script "$D/test/original.lua"
