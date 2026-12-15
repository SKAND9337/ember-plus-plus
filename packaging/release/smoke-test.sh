#!/usr/bin/env bash
# Opens and closes the picker in a private headless compositor.
# Usage: smoke-test.sh COMMAND   Needs sway, grim, and Noto Color Emoji.
set -euo pipefail

picker="$(realpath -- "$1")"
work="$(mktemp -d)"
export XDG_RUNTIME_DIR="$work" XDG_STATE_HOME="$work/state" XDG_CONFIG_HOME="$work/config"
export WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1
export QT_FORCE_STDERR_LOGGING=1 SWAYSOCK="$work/sway.sock"
unset WAYLAND_DISPLAY DISPLAY

cleanup() {
    status=$?
    trap - EXIT
    kill "${resident:-}" "${compositor:-}" 2>/dev/null || true
    wait 2>/dev/null || true
    if ((status != 0)); then
        echo "Smoke test failed. Logs follow."
        cat "$work"/*.log
    fi
    rm -rf "$work"
    exit "$status"
}
trap cleanup EXIT

wait_for() {
    for _ in {1..100}; do
        if "$@" >/dev/null 2>&1; then return 0; fi
        sleep 0.1
    done
    echo "Timed out waiting for: $*"
    return 1
}

has_socket() { compgen -G "$work/wayland-*" >/dev/null && [[ -S "$SWAYSOCK" ]]; }
is_listening() { [[ -n "$(find "$work" -maxdepth 1 -type s -name '*emoji-picker*')" ]]; }
is_closed() { grim -t ppm "$work/now.ppm" && cmp "$work/empty.ppm" "$work/now.ppm"; }
is_open() { grim -t ppm "$work/now.ppm" && ! cmp "$work/empty.ppm" "$work/now.ppm"; }

echo 'output * resolution 1280x720' >"$work/sway.conf"
sway --config "$work/sway.conf" >"$work/sway.log" 2>&1 &
compositor=$!
wait_for has_socket
for socket in "$work"/wayland-*; do
    if [[ -S "$socket" ]]; then WAYLAND_DISPLAY="${socket##*/}"; fi
done
export WAYLAND_DISPLAY

"$picker" >"$work/picker.log" 2>&1 &
resident=$!
# Toggling without a resident would start a second one.
wait_for is_listening
grim -t ppm "$work/empty.ppm"
"$picker" --toggle
wait_for is_open
"$picker" --toggle
wait_for is_closed
"$picker" --quit
wait "$resident"
echo "The picker opened, closed, and quit cleanly."
