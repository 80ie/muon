cmake_minimum_required(VERSION 3.25)
project(jian LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.9 REQUIRED COMPONENTS Widgets DBus Network Test)
find_package(KF6IconThemes 6.0 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb xcb-composite xcb-xfixes)
qt_standard_project_setup()

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(jiancore STATIC
    src/media/coverart.cpp
    src/media/mpris.cpp
    src/media/player.cpp
    src/media/pulse.cpp
    src/paint/bevel.cpp
    src/paint/font.cpp
    src/paint/sheet.cpp
    src/panel/config.cpp
    src/panel/dock.cpp
    src/panel/editoverlay.cpp
    src/panel/layout.cpp
    src/panel/order.cpp
    src/panel/panel.cpp
    src/panel/popout.cpp
    src/panel/windowclass.cpp
    src/sdk/services.cpp
    src/settings/asktosave.cpp
    src/settings/exportspage.cpp
    src/settings/historypage.cpp
    src/settings/imagepage.cpp
    src/settings/layoutpage.cpp
    src/settings/paletteeditor.cpp
    src/settings/palettepage.cpp
    src/settings/presetspage.cpp
    src/settings/rampstrip.cpp
    src/settings/settingswindow.cpp
    src/palette/export.cpp
    src/palette/extract.cpp
    src/palette/library.cpp
    src/palette/oklab.cpp
    src/palette/palette.cpp
    src/palette/scheme.cpp
    src/widgets/catalog.cpp
    src/widgets/foreignslot.cpp
    src/widgets/itemstore.cpp
    src/widgets/shelfwidget.h
    src/x11/atoms.cpp
    src/x11/client.cpp
    src/x11/connection.cpp
    src/x11/pages.cpp
    src/x11/reply.cpp
    src/x11/requests.cpp
    src/x11/thumbnails.cpp
    src/x11/trace.cpp
    src/x11/windowmodel.cpp)
target_include_directories(jiancore PUBLIC src)
qt_add_resources(jiancore exports PREFIX / FILES
    exports/fvwm/target.ini exports/fvwm/template
    exports/gtk3/target.ini exports/gtk3/template
    exports/gtk4/target.ini exports/gtk4/template
    exports/kde/target.ini exports/kde/template
    exports/qt5ct/target.ini exports/qt5ct/template
    exports/qt6ct/target.ini exports/qt6ct/template)
qt_add_resources(jiancore icons PREFIX / FILES icons/speaker.png icons/speaker-muted.png)
qt_add_resources(jiancore fonts PREFIX / FILES
    fonts/tt2001m_.ttf fonts/tt2002m_.ttf fonts/tt2003m_.ttf fonts/tt2004m_.ttf
    fonts/tt2009m_.ttf fonts/tt2011m_.ttf)
target_link_libraries(jiancore PUBLIC Qt6::Widgets Qt6::DBus Qt6::Network PkgConfig::XCB
    KF6::IconWidgets)

# Each type of item is a static plug-in; the program and the tests that need one link it in.
qt_add_plugin(clock STATIC CLASS_NAME ClockPlugin
    src/widgets/clock.cpp src/widgets/clocklayout.cpp src/widgets/clockplugin.cpp)
qt_add_plugin(worldview STATIC CLASS_NAME WorldViewPlugin
    src/widgets/worldlayout.cpp src/widgets/worldpaint.cpp src/widgets/worldview.cpp
    src/widgets/worldviewplugin.cpp)
qt_add_plugin(tasks STATIC CLASS_NAME TasksPlugin
    src/widgets/tasklayout.cpp src/widgets/tasks.cpp src/widgets/tasksplugin.cpp)
qt_add_plugin(separator STATIC CLASS_NAME SeparatorPlugin
    src/widgets/separator.cpp src/widgets/separatorplugin.cpp)
qt_add_plugin(media STATIC CLASS_NAME MediaPlugin
    src/widgets/media.cpp src/widgets/mediaformat.cpp src/widgets/medialayout.cpp
    src/widgets/mediapage.cpp src/widgets/mediapaint.cpp src/widgets/mediaplugin.cpp
    src/widgets/trackstyle.cpp)
qt_add_plugin(sound STATIC CLASS_NAME SoundPlugin
    src/widgets/sound.cpp src/widgets/soundlayout.cpp src/widgets/soundplugin.cpp)
qt_add_plugin(tray STATIC CLASS_NAME TrayPlugin src/widgets/tray.cpp src/widgets/trayplugin.cpp)
set(itemTypes clock worldview tasks separator media sound tray)
foreach(type ${itemTypes})
    target_link_libraries(${type} PRIVATE jiancore)
endforeach()
add_library(builtins INTERFACE)
target_link_libraries(builtins INTERFACE ${itemTypes})

# Draws the panel with canned data, and so needs every item.
add_library(render STATIC src/panel/render.cpp)
target_link_libraries(render PUBLIC jiancore builtins)

add_executable(jian src/main.cpp)
target_link_libraries(jian PRIVATE jiancore render builtins)
include(GNUInstallDirs)
install(TARGETS jian)
install(FILES jian.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

enable_testing()
add_subdirectory(tests)
