#!/bin/bash
# Builds the RPM of a commit, HEAD if none is given, into build/rpm.
set -euo pipefail
cd "$(dirname "$0")/.."

mkdir -p build/rpm
# An older Fedora than the ones in use: what it builds runs on the later ones too.
git archive "${1:-HEAD}" | docker run --rm -i registry.fedoraproject.org/fedora:43 bash -euc '
    exec 3>&1 >&2
    mkdir /src
    tar x -C /src
    dnf -y install cmake ninja-build gcc-c++ rpm-build qt6-qtbase-devel kf6-kiconthemes-devel \
        kf6-kwindowsystem-devel kwayland-devel layer-shell-qt-devel libdbusmenu-lxqt-devel \
        tomlplusplus-devel libxcb-devel dbus-daemon dejavu-sans-fonts
    # A Qt built with this flag refuses to start a program built without it.
    cmake -S /src -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_FLAGS=-mno-direct-extern-access
    cmake --build /build
    # The golden of sheet has its labels in the font of the desktop that drew it.
    ctest --test-dir /build --output-on-failure --exclude-regex "^sheet$"
    cd /build
    cpack -G RPM
    tar c *.rpm >&3
' | tar xv -C build/rpm
