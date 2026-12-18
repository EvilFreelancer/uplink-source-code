#!/bin/sh
# Run only under a private X server, never send input to the user's desktop.
set -eu
if [ "${1:-}" != --inside ]; then
    exec xvfb-run -a -s '-screen 0 2560x1080x24' sh "$0" --inside "$@"
fi
shift
export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
home=$(mktemp -d)
export HOME="$home"
pid=
cleanup() {
    if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || true; fi
    rm -rf "$home"
}
trap cleanup EXIT
run() {
    expected=$1
    shift
    bmp="$HOME/.uplink/screenshot.bmp"
    rm -f "$bmp" "$HOME/.uplink/debug.log"
    "$@" &
    pid=$!
    timeout 10 xdotool search --sync --onlyvisible --pid "$pid" --name '^uplink$' windowfocus
    # SDL queues the key until the main loop starts. The log may still be buffered.
    xdotool key F9
    for n in $(seq 1 50); do
        if [ -s "$bmp" ]; then break; fi
        kill -0 "$pid"
        sleep .1
    done
    if [ ! -s "$bmp" ]; then
        echo "No F9 screenshot for $expected" >&2
        exit 1
    fi
    if [ "$expected" = 1600x1000 ]; then
        cp "$HOME/.uplink/options" "$HOME/startup-options"
    fi
    xdotool key F12
    wait "$pid"
    pid=
    actual=$(identify -format '%wx%h' "$bmp")
    echo "Expected $expected, got $actual"
    test "$actual" = "$expected"
    grep -q 'Creating main menu' "$HOME/.uplink/debug.log"
}
run 2560x1080 "$1" -game_firsttime
run 1366x768 "$1" -graphics_fullscreen '!graphics_screenwidth' 1366 '!graphics_screenheight' 768
run 1366x768 "$1"
run 1024x768 "$1" +graphics_fullscreen +graphics_safemode
run 2560x1080 "$1" -graphics_safemode +graphics_fullscreen '!graphics_screenwidth' 9999 '!graphics_screenheight' 9999
run 1600x1000 env LD_PRELOAD="$2" "$1" -graphics_fullscreen '!graphics_screenwidth' 800 '!graphics_screenheight' 500
run 800x500 "$1"
# Before a clean shutdown, the startup copy is all that would survive a crash.
cp "$HOME/startup-options" "$HOME/.uplink/options"
run 800x500 "$1"
