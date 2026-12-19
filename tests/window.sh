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
    if [ "${toggle_language:-no}" != no ]; then
        # Click in window coordinates, not desktop coordinates (the window may be centred).
        window=$(xdotool search --onlyvisible --pid "$pid" --name '^uplink$' | head -1)
        if [ "$toggle_language" = settings ]; then
            # Select Russian twice in Options. The active choice must not toggle off.
            xdotool mousemove --window "$window" 1823 750 sleep .15 click 1 sleep .5 \
                mousemove --window "$window" 1755 969 sleep .15 click --repeat 2 --delay 250 1 sleep .25
        else
            xdotool mousemove --window "$window" 1780 45 sleep .15 click 1 sleep .25
        fi
    fi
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
grep -q 'UI layout: 1707x720 fullscreen' "$HOME/.uplink/debug.log"
run 1366x768 "$1" -graphics_fullscreen '!graphics_screenwidth' 1366 '!graphics_screenheight' 768
run 1366x768 "$1"
grep -q 'UI layout: 1366x768 windowed' "$HOME/.uplink/debug.log"
run 1024x768 "$1" +graphics_fullscreen +graphics_safemode
grep -q 'UI layout: 1024x768 windowed' "$HOME/.uplink/debug.log"
run 2560x1080 "$1" -graphics_safemode +graphics_fullscreen '!graphics_screenwidth' 9999 '!graphics_screenheight' 9999
run 1600x1000 env LD_PRELOAD="$2" "$1" -graphics_fullscreen '!graphics_screenwidth' 800 '!graphics_screenheight' 500
run 800x500 "$1"
# Before a clean shutdown, the startup copy is all that would survive a crash.
cp "$HOME/startup-options" "$HOME/.uplink/options"
run 800x500 "$1"
run 1920x1080 "$1" '!graphics_screenwidth' 1920 '!graphics_screenheight' 1080
grep -q 'UI layout: 1280x720 windowed' "$HOME/.uplink/debug.log"
# Check rendered glyphs, not just layout size. This crop excludes the New User icon.
label_width() {
    convert "$bmp" -crop 205x56+1590+606 +repage -trim -format '%w' info:
}
auto_width=$(label_width)
run 1920x1080 "$1" '!graphics_uiscale' 200
run 1920x1080 "$1"
grep -q 'UI layout: 960x540 windowed' "$HOME/.uplink/debug.log"
large_width=$(label_width)
run 1024x768 "$1" +graphics_safemode
grep -q 'UI layout: 1024x768 windowed' "$HOME/.uplink/debug.log"
run 1920x1080 "$1" -graphics_safemode '!graphics_screenwidth' 1920 '!graphics_screenheight' 1080
grep -q 'UI layout: 960x540 windowed' "$HOME/.uplink/debug.log"
echo "Full HD label widths at 150% and 200%: $auto_width, $large_width"
test "$auto_width" -gt 65 && test "$large_width" -gt "$auto_width"
run 1920x1080 "$1" '!graphics_uiscale' 0 -graphics_buttonanimations
run 1920x1080 "$1"
grep -q 'UI layout: 1280x720 windowed' "$HOME/.uplink/debug.log"
# The heading widths are nearly identical. Compare the first line of login help
# instead, and guard against falling back to the tiny bitmap body text.
help_size() {
    convert "$bmp" -crop 351x24+804+450 +repage -trim -format '%wx%h' info:
}
russian_help=$(help_size)
toggle_language=yes run 1920x1080 "$1"
english_help=$(help_size)
echo "Full HD login help, Russian: $russian_help, English: $english_help"
test "${english_help#*x}" -ge 14 && test "$english_help" != "$russian_help"
test "$(label_width)" -gt 105
run 1920x1080 "$1"
test "$(help_size)" = "$english_help"
toggle_language=settings run 1920x1080 "$1"
run 1920x1080 "$1"
test "$(help_size)" = "$russian_help"
