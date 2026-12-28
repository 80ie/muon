# Packaging

`packaging/rpm.sh [commit]` builds an RPM into `build/rpm`, in a Fedora 43 container that is
removed after. It needs Docker, and fetches about 400 MB of packages each time. The version is
that of `project()` in `CMakeLists.txt`, the package's fields are the `CPACK_` ones there.
A release is that file: `gh release create v<version> build/rpm/<file> --target <commit>`.

- Built on Fedora 43 with its updates, for that and later: Qt 6.10.3 and glibc 2.42 there (2026-12-27),
  Qt 6.12.1 and glibc 2.44 on 45. 42 is out of support and its KWayland too old. Run on 44, not on 45.
- What a library is called says nothing of its version, so `kwayland >= 6.7` is required by name.
- stalonetray is recommended only beside fvwm3: a KDE desktop has no use for either.
- `-mno-direct-extern-access`: without it the program did not start on Gentoo's Qt 6.12.1, which
  is built with it: `_ZN12QLocalServer16staticMetaObjectE: ... error due to
  GNU_PROPERTY_1_NEEDED_INDIRECT_EXTERN_ACCESS`. With it, one binary draws the same `--render`,
  to the pixel, on that Qt and on Fedora 43's. Whether Fedora 45's Qt has the flag is not known.
- A package of this machine's own build is no use elsewhere: its Qt is compiled for the
  processor (`-march=alderlake`).
- The script leaves out the `sheet` test. `--render-sheet` writes its labels in the desktop's
  font, so its golden matches only where that font is the same; in the container the samples
  matched and the labels did not. `worldview` wants DejaVu Sans installed.
- Installed in a clean container, under fvwm3 1.1.4 on Xvfb with the lines of the README, the
  panel docks and starts `stalonetray`.
