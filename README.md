![](docs/themes.png)

Under development!

Qt6 vertical panel for my FVWM desktop.

## Build

- C++20 compiler, CMake 3.25, pkg-config
- Qt 6.9: Widgets, DBus, Network, Test
- KDE Frameworks 6: KIconThemes
- KWayland 6.7
- layer-shell-qt 6.6
- toml++ 3
- libxcb: composite, res, xfixes

```sh
cmake --preset release
cmake --build --preset release -j
```

## Install

```sh
cmake --install build/release --prefix ~/.local
```

Optional, at run time:

- `stalonetray`: Tray
- `pactl`: Sound
- `fvwm3`: World View

In `~/.fvwm/config`:

```
Style muon !Title, !Handles, BorderWidth 0
AddToFunc StartFunction I Exec exec muon
```
