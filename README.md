<img width="135" height="135" alt="ember-plus-plus-small" src="https://github.com/user-attachments/assets/d11b2649-555f-4215-b0ed-e4d506555f82" />

# Ember++

Ember++ is a native Qt Quick emoji picker for Wayland. Its command and Arch package are `emberpp`. Existing history and theme files stay under `emoji-picker` so upgrades keep your recents, skin tone, and Noctalia palette. The English Emojibase catalog is built into the executable. The picker hides emoji that the installed Noto Color Emoji font cannot shape as a single glyph.

## Download a release

Tagged releases publish an x86_64 AppImage, a binary tarball, and SHA-256 checksums. The AppImage includes the Qt application runtime. Both formats still use the host Wayland session and require `wtype`, `wl-clipboard`, and an emoji font. The tarball also requires the system Qt 6 and LayerShellQt libraries.

Run the AppImage directly after marking it executable. For the tarball, extract it and run `./install.sh`; it installs the command under `~/.local/bin` and the launcher and icon under `~/.local/share`.

The release build runs on Ubuntu 26.04 and is checked on Ubuntu 26.04 and Fedora 45. Older versions may need a source build against their Qt and LayerShellQt packages.

## Build on Arch Linux

From the project directory, install the dependencies and build with the release preset.

```sh
sudo pacman -S --needed base-devel cmake ninja pkgconf qt6-base qt6-declarative qt6-shadertools layer-shell-qt wayland wtype wl-clipboard noto-fonts-emoji
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure
./build/release/emberpp --toggle
```

Run `(cd packaging/arch && makepkg -si)` from this checkout to build and install the native package. The PKGBUILD uses the local source tree and replaces the earlier `emoji-picker` package. The `debug` CMake preset enables AddressSanitizer and UndefinedBehaviorSanitizer.

## Build on Ubuntu or Fedora

Install the build tools and native development libraries, then use the same CMake commands on either distro.

Ubuntu 26.04:

```sh
sudo apt install build-essential cmake ninja-build pkg-config \
  liblayershellqtinterface-dev libwayland-dev wayland-protocols \
  qt6-base-dev qt6-declarative-dev qt6-shadertools-dev qt6-wayland-dev
sudo apt install wtype wl-clipboard fonts-noto-color-emoji
```

Fedora 45:

```sh
sudo dnf install gcc-c++ cmake ninja-build pkgconf-pkg-config \
  layer-shell-qt-devel wayland-devel wayland-protocols-devel \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtshadertools-devel \
  qt6-qtwayland-devel
sudo dnf install wtype wl-clipboard google-noto-color-emoji-fonts
```

Then configure, build, and run the test suite with the CMake commands above. The release workflow also builds and tests on these Ubuntu and Fedora versions.

## Use

Bind `emberpp --toggle --method=paste` to a compositor shortcut. It starts the resident picker as needed. Use `emberpp` at session startup to preload it and `emberpp --quit` to stop it.

| Key | Action |
| --- | --- |
| Typing | Search the emoji catalog |
| Arrows | Move through results |
| F2 | Open the skin tone dropdown. Use arrows and Enter to choose, or Esc to dismiss. |
| Enter | Insert the current emoji or the queued batch |
| Shift+Enter / Shift+click | Add to the batch, up to 32 emoji |
| Ctrl+C | Copy the selected emoji or queued batch |
| Esc | Close |

Click a tile to insert or use the dropdown next to the search field to change the preferred skin tone. Queued emoji preserve the tone they had when added. Click the queue count in the search field to clear the batch. Recent and frequently used emoji appear first when the search is empty. History includes copy-only selections. The tone and history are stored in `${XDG_STATE_HOME:-$HOME/.local/state}/emoji-picker/history.json`.

Use **−** and **+** in the footer to resize the emoji tiles. Sizes range from 10 columns at the smallest to 5 at the largest. The picker remembers the size across restarts.

### Insertion

Clipboard paste with Ctrl+V is the default. The Umbriel spike confirmed paste in Kitty, VS Code, and Discord. Direct typing produced missing glyphs in VS Code and Discord.

- `emberpp --toggle --method=type` tries direct typing and falls back to clipboard paste on a failed start or nonzero exit.
- `emberpp --toggle --method=paste --paste-shortcut=ctrl-shift-v` uses Ctrl+Shift+V. Other shortcut values are `ctrl-v` and `shift-insert`.
- `emberpp --toggle --method=copy` leaves the emoji on the clipboard for manual pasting.

Options passed to a resident launch set its defaults. Options passed with `--toggle` apply to that opening. Paste replaces the regular clipboard. A zero exit code from `wtype` cannot confirm delivery, so use paste if an app drops or corrupts text. The compositor must expose the virtual keyboard protocol for typing and synthetic paste. Copy only remains available when the clipboard works without it.

## Compositor configuration

Merge the examples into the existing compositor config. Replace any existing binding for the same chord and append the command to an existing autostart list where applicable.

- [Umbriel](examples/umbriel.toml) uses the `emberpp` layer namespace. Its rule uses live blur for the windows behind the picker and an alpha cutoff of `0.4` to mask the transparent corners. The glass interior has an alpha of about `0.48`, so a cutoff of `1.0` skips it. [Umbriel layer rules](https://docs.noctalia.dev/umbriel/layer-rules/).
- [Hyprland](examples/hyprland.lua) uses Lua bindings, startup, and layer rules. [Hyprland layer rules](https://wiki.hypr.land/configuring/core/rules/layer-rules/).
- [Niri](examples/niri.kdl) includes a layer rule and startup command. Add the bind inside your existing `binds` block. [Niri layer rules](https://niri-wm.github.io/niri/Configuration:-Layer-Rules.html).

## Noctalia v5

Copy [the template](examples/noctalia-theme.json) to `${XDG_CONFIG_HOME:-$HOME/.config}/noctalia/templates/emoji-picker.json`. Copy [the user template entry](examples/noctalia.toml) to a TOML file under that same Noctalia config directory, such as `emoji-picker.toml`. Noctalia renders its dark palette roles into `~/.config/emoji-picker/theme.json` by default. The resident reloads the rendered file after updates or atomic replacement and uses its built-in colors if the file is missing or invalid. Themes without `hover` and `onHover` use the tertiary container and its matching foreground for hover. [Noctalia template reference](https://docs.noctalia.dev/noctalia/theming/templates/).

The applied skin tone and queued emoji use the primary container. The search field and the result under the arrow key cursor use a secondary focus ring. A focused result uses the secondary container unless it is already queued, in which case the ring sits over its primary container. Only controls without a focus or chosen state show the hover color. [Noctalia state color guidelines](https://github.com/noctalia-dev/noctalia/blob/main/CONTRIBUTING.md#state-colors).

The picker draws its glass from the surface and tertiary palette roles, with chromatic dispersion on its curved rim. Desktop blur is supplied by the compositor. Qt Quick's software backend uses a static tinted gradient. Visual references are [Liquid Glass Music Player](https://liquidglassdesign.com/gallery/liquid-glass-music-player) and [Vitro](https://github.com/itshedimisawi/vitro).

## Local performance checks

```sh
QT_FORCE_STDERR_LOGGING=1 QT_LOGGING_RULES='emberpp.timing.info=true' emberpp
```

Start that command after stopping any existing resident. Toggle from a keybind and read the time from resident handling to its first submitted frame. Compositor presentation adds its own latency. The same logging rule reports synchronous search update times. With the picker hidden, use `ps -C emberpp -o pid,rss,%cpu` for resident RSS and `top -p PID` for interval CPU.

The dataset provenance and license are under [data/](data/README.md).
