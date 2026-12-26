# Packaging

`packaging/rpm.sh [commit]` builds an RPM into `build/rpm`, in a Fedora 42 container that is
removed after. It needs Docker, and fetches about 390 MB of packages each time. The version is
that of `project()` in `CMakeLists.txt`, the package's fields are the `CPACK_` ones there.
A release is that file: `gh release create v<version> build/rpm/<file> --target <commit>`.

- Built on Fedora 42 with its updates, for that and later: Qt 6.10.2 and glibc 2.41 there, Qt 6.12.1 and
  glibc 2.44 on 45 (2026-12-25, `dnf repoquery --releasever=45`, where every requirement of
  0.1.0 resolves). Not yet run on 45 itself.
- `-mno-direct-extern-access`: without it the program did not start on Gentoo's Qt 6.12.1, which
  is built with it: `_ZN12QLocalServer16staticMetaObjectE: ... error due to
  GNU_PROPERTY_1_NEEDED_INDIRECT_EXTERN_ACCESS`. With it, one binary draws the same `--render`,
  to the pixel, on that Qt and on Fedora 42's. Whether Fedora 45's Qt has the flag is not known.
- A package of this machine's own build is no use elsewhere: its Qt is compiled for the
  processor (`-march=alderlake`).
- The script leaves out the `sheet` test. `--render-sheet` writes its labels in the desktop's
  font, so its golden matches only where that font is the same; in the container the samples
  matched and the labels did not. `worldview` wants DejaVu Sans installed.
- Installed in a clean container, under fvwm3 1.1.4 on Xvfb with the lines of the README, the
  panel docks and starts `stalonetray`.
