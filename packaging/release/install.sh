#!/usr/bin/env bash
set -euo pipefail

bundle_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
data_home="${XDG_DATA_HOME:-"$HOME/.local/share"}"

install -Dm755 "$bundle_dir/usr/bin/emoji-picker" "$HOME/.local/bin/emoji-picker"
install -Dm644 \
    "$bundle_dir/usr/share/applications/ember-plus-plus.desktop" \
    "$data_home/applications/ember-plus-plus.desktop"
install -Dm644 \
    "$bundle_dir/usr/share/icons/hicolor/512x512/apps/ember-plus-plus.png" \
    "$data_home/icons/hicolor/512x512/apps/ember-plus-plus.png"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$data_home/applications" >/dev/null
fi

printf 'Installed Ember++ to %s\n' "$HOME/.local/bin/emoji-picker"
printf 'The system must provide Qt 6, LayerShellQt, wtype, wl-clipboard, and an emoji font.\n'
