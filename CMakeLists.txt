cmake_minimum_required(VERSION 3.25)
project(muon VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.9 REQUIRED COMPONENTS Widgets DBus Network Test)
find_package(KF6IconThemes 6.0 REQUIRED)
find_package(KF6WindowSystem 6.19 REQUIRED)
find_package(KWayland 6.7 REQUIRED)
find_package(LayerShellQt 6.6 REQUIRED)
find_package(dbusmenu-lxqt REQUIRED)
find_package(tomlplusplus 3 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb xcb-composite xcb-res xcb-xfixes)
qt_standard_project_setup()
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_compile_options(-Wall -Wextra -Wpedantic)

# The build tree has the layout of an install, so that a program run from it finds its library
# and plug-ins by the paths an installed one does.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
set(CMAKE_INSTALL_RPATH "$ORIGIN/../lib")

# What the program shares with its plug-ins, the SDK, and with itself.
add_library(muoncore SHARED
    src/media/coverart.cpp
    src/media/mpris.cpp
    src/media/player.cpp
    src/media/pulse.cpp
    src/paint/bevel.cpp
    src/paint/font.cpp
    src/paint/sheet.cpp
    src/paint/titlebar.cpp
    src/panel/config.cpp
    src/panel/configini.cpp
    src/panel/configtoml.cpp
    src/panel/configtomlwrite.cpp
    src/panel/group.cpp
    src/panel/layout.cpp
    src/panel/lineup.cpp
    src/panel/lineupwidgets.cpp
    src/panel/lineupwindows.cpp
    src/panel/order.cpp
    src/panel/panel.cpp
    src/panel/popout.cpp
    src/panel/shelves.cpp
    src/sdk/fontgroup.cpp
    src/sdk/section.cpp
    src/sdk/services.cpp
    src/settings/asktosave.cpp
    src/settings/colorgrid.cpp
    src/settings/colorpatch.cpp
    src/settings/colorselector.cpp
    src/settings/colorwell.cpp
    src/settings/dropper.cpp
    src/settings/exportspage.cpp
    src/settings/historypage.cpp
    src/settings/imagepage.cpp
    src/settings/itemheader.cpp
    src/settings/itempage.cpp
    src/settings/layoutpage.cpp
    src/settings/shelfpage.cpp
    src/settings/newitempage.cpp
    src/settings/pagefooter.cpp
    src/settings/paletteeditor.cpp
    src/settings/palettepage.cpp
    src/settings/placement.cpp
    src/settings/presetspage.cpp
    src/settings/rampstrip.cpp
    src/settings/settingswindow.cpp
    src/settings/shelfnodes.cpp
    src/settings/shelftree.cpp
    src/settings/workspacepage.cpp
    src/palette/export.cpp
    src/palette/extract.cpp
    src/palette/library.cpp
    src/palette/oklab.cpp
    src/palette/palette.cpp
    src/palette/scheme.cpp
    src/palette/widgetpalette.cpp
    src/widgets/catalog.cpp
    src/widgets/itemstore.cpp
    src/widgets/shelfwidget.h
    src/wayland/kwinwindowmodel.cpp
    src/wayland/layerdock.cpp
    src/windows/appicons.cpp
    src/windows/client.cpp
    src/windows/pages.cpp
    src/windows/trace.cpp
    src/x11/atoms.cpp
    src/x11/connection.cpp
    src/x11/dockhints.cpp
    src/x11/foreignslot.cpp
    src/x11/fvwm.cpp
    src/x11/reply.cpp
    src/x11/requests.cpp
    src/x11/thumbnails.cpp
    src/x11/windowclass.cpp
    src/x11/xwindowmodel.cpp)
# toml++'s library is built with exceptions and muon uses none: take its headers alone.
target_include_directories(muoncore PRIVATE
    $<TARGET_PROPERTY:tomlplusplus::tomlplusplus,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(muoncore PRIVATE TOML_HEADER_ONLY=1 TOML_EXCEPTIONS=0)
set_target_properties(muoncore PROPERTIES OUTPUT_NAME muon EXPORT_NAME muon SOVERSION 0)
target_sources(muoncore PUBLIC FILE_SET HEADERS BASE_DIRS src FILES
    src/media/coverart.h
    src/media/mpris.h
    src/media/player.h
    src/media/pulse.h
    src/paint/bevel.h
    src/paint/font.h
    src/paint/titlebar.h
    src/palette/palette.h
    src/sdk/fontgroup.h
    src/sdk/itemplugin.h
    src/sdk/section.h
    src/sdk/services.h
    src/widgets/itemstore.h
    src/widgets/shelfwidget.h
    src/windows/appicons.h
    src/windows/client.h
    src/windows/pages.h
    src/windows/trace.h
    src/windows/windowmodel.h
    src/x11/atoms.h
    src/x11/connection.h
    src/x11/foreignslot.h
    src/x11/fvwm.h
    src/x11/reply.h
    src/x11/thumbnails.h
    src/x11/xwindowmodel.h)
qt_add_resources(muoncore exports PREFIX / FILES
    exports/fvwm/target.ini exports/fvwm/template
    exports/gtk3/target.ini exports/gtk3/template
    exports/gtk4/target.ini exports/gtk4/template
    exports/kde/target.ini exports/kde/template
    exports/qt5ct/target.ini exports/qt5ct/template
    exports/qt6ct/target.ini exports/qt6ct/template)
qt_add_resources(muoncore icons PREFIX / FILES icons/speaker.png icons/speaker-muted.png
    icons/settings/tree/tree_all-shelves.png icons/settings/tree/tree_workspace.png
    icons/settings/tree/tree_shelf.png icons/settings/tree/tree_plugin.png
    icons/settings/tree/new_item.png icons/settings/tree/warning.png
    icons/settings/tree/palette.png icons/settings/tree/generate.png
    icons/settings/tree/palette_presets.png icons/settings/tree/palette_history.png
    icons/settings/tree/palette_exports.png icons/settings/tree/clock.png
    icons/settings/tree/world-view.png icons/settings/tree/tasks.png icons/settings/tree/sep.png
    icons/settings/tree/media.png icons/settings/tree/sound.png icons/settings/tree/tray.png
    icons/settings/tree/group.png
    icons/settings/big/all_shelves.png icons/settings/big/workspace.png
    icons/settings/big/shelf.png icons/settings/big/plugin.png icons/settings/big/palette.png
    icons/settings/big/palette_generate.png icons/settings/big/palette_presets.png
    icons/settings/big/palette_history.png icons/settings/big/palette_exports.png
    icons/settings/big/clock.png icons/settings/big/world-view.png icons/settings/big/tasks.png
    icons/settings/big/sep.png icons/settings/big/media.png icons/settings/big/audio.png
    icons/settings/big/tray.png icons/settings/big/group.png)
qt_add_resources(muoncore photon PREFIX / FILES photon/picker.pal)
qt_add_resources(muoncore fonts PREFIX / FILES
    fonts/tt2001m_.ttf fonts/tt2002m_.ttf fonts/tt2003m_.ttf fonts/tt2004m_.ttf
    fonts/tt2009m_.ttf fonts/tt2011m_.ttf)
target_link_libraries(muoncore PUBLIC Qt6::Widgets Qt6::DBus Qt6::Network
    $<BUILD_INTERFACE:PkgConfig::XCB> $<INSTALL_INTERFACE:PkgConfig::XCB>
    PRIVATE LayerShellQt::Interface Plasma::KWaylandClient)

# A type of item: its widget in a static library, which its tests link too, and its plug-in, a
# module made of the library and the plug-in's own source.
function(add_item type)
    add_library(${type}widget STATIC ${ARGN})
    target_link_libraries(${type}widget PUBLIC muoncore)
    qt_add_plugin(${type} SHARED src/widgets/${type}plugin.cpp)
    target_link_libraries(${type} PRIVATE ${type}widget)
    set_target_properties(${type} PROPERTIES PREFIX ""
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/muon/plugins INSTALL_RPATH "$ORIGIN/../..")
    install(TARGETS ${type} LIBRARY DESTINATION lib/muon/plugins)
endfunction()

add_item(clock src/widgets/clock.cpp src/widgets/clockfield.cpp src/widgets/clockformat.cpp
    src/widgets/clocklayout.cpp src/widgets/clockpage.cpp)
add_item(worldview src/widgets/worldlayout.cpp src/widgets/worldpaint.cpp
    src/widgets/worldview.cpp src/widgets/worldviewpage.cpp
    src/x11/fvwmpager.cpp)
add_item(tasks src/widgets/tasklayout.cpp src/widgets/taskpaint.cpp
    src/widgets/taskrow.cpp src/widgets/tasks.cpp)
add_item(separator src/widgets/separator.cpp)
add_item(media src/widgets/media.cpp src/widgets/mediaformat.cpp src/widgets/medialayout.cpp
    src/widgets/mediapage.cpp src/widgets/mediapaint.cpp src/widgets/trackstyle.cpp)
add_item(sound src/widgets/sound.cpp src/widgets/soundlayout.cpp)
target_link_libraries(soundwidget PRIVATE KF6::IconWidgets)
add_item(tray src/tray/statusitems.cpp src/wayland/statustray.cpp src/widgets/trayslot.cpp
    src/x11/tray.cpp)
target_link_libraries(traywidget PRIVATE KF6::WindowSystem dbusmenu-lxqt)
set(itemTypes clock worldview tasks separator media sound tray)
# What a program that finds the built-ins needs built first.
add_custom_target(builtins DEPENDS ${itemTypes})

# Draws the panel with canned data.
add_library(render STATIC src/panel/render.cpp)
target_link_libraries(render PUBLIC muoncore)

add_executable(muon src/main.cpp)
target_link_libraries(muon PRIVATE muoncore render)
add_dependencies(muon builtins)
install(TARGETS muon)
install(FILES muon.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

# What a plug-in built elsewhere needs: the library, its headers and a CMake package for them.
install(TARGETS muoncore EXPORT muonTargets LIBRARY DESTINATION lib
    FILE_SET HEADERS DESTINATION include/muon INCLUDES DESTINATION include/muon)
install(EXPORT muonTargets NAMESPACE muon:: DESTINATION lib/cmake/muon)
configure_package_config_file(cmake/muonConfig.cmake.in muonConfig.cmake
    INSTALL_DESTINATION lib/cmake/muon)
write_basic_package_version_file(muonConfigVersion.cmake COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/muonConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/muonConfigVersion.cmake DESTINATION lib/cmake/muon)

set(CPACK_PACKAGE_VENDOR 80ie)
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Desktop shelves for X11 and Wayland")
set(CPACK_RPM_PACKAGE_DESCRIPTION ${CPACK_PACKAGE_DESCRIPTION_SUMMARY})
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES ON)
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE LicenseRef-None)
# Qt SVG's plug-in draws the icons of a theme and nothing links it. KWayland's library has the same
# name in every version.
set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtsvg, kwayland >= 6.7")
# Directories that belong to other packages.
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/lib/cmake /usr/share/applications)
# CPack has no variable for these.
set(CPACK_RPM_SPEC_MORE_DEFINE "Recommends: (stalonetray if fvwm3), pulseaudio-utils")
include(CPack)

enable_testing()
add_subdirectory(tests)
