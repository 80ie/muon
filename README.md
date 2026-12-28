![](docs/themes.png)

Under development!

Qt6 vertical panel for my FVWM desktop.

## Build

- C++20 compiler, CMake 3.25, pkg-config
- Qt 6.9: Widgets, DBus, Network, Test
- KDE Frameworks 6: KIconThemes, KWindowSystem 6.19
- KWayland 6.7
- layer-shell-qt 6.6
- libdbusmenu-lxqt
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

- `stalonetray`: Tray on X
- `pactl`: Sound
- `fvwm3`: World View on X

In `~/.fvwm/config`:

```
Style muon !Title, !Handles, BorderWidth 0
AddToFunc StartFunction I Exec exec muon
```

On KDE Plasma, add Muon under Autostart in System Settings.

## Keybinds

`muon --toggle left` opens or closes the shelf on that edge: `left`, `right`, `top` or `bottom`.

In `~/.fvwm/config`, for Super+F1:

```
Key F1 A 4 Exec exec muon --toggle left
```

On KDE Plasma, add it as a command under Shortcuts in System Settings.
