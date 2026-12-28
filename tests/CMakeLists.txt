foreach(name appicons asktosave colorgrid colorpatch font fontgroup palette widgetpalette export extract library scheme paletteeditor palettepage placement settingswindow sheet bevel layout lineup order shelves config configini configtoml itemstore dock clock clockfield client pages tasklayout taskrow tasks thumbnails tray worldlayout worldview panel player pulse coverart media mediaformat medialayout soundlayout registry)
    add_executable(${name}_test ${name}_test.cpp)
    target_link_libraries(${name}_test PRIVATE muoncore Qt6::Test)
    add_test(NAME ${name} COMMAND ${name}_test)
endforeach()
set_tests_properties(asktosave bevel font fontgroup settingswindow palettepage placement sheet clock clockfield worldview lineup panel shelves registry media soundlayout tasks PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=")
# OpenSSL, which Qt loads for QNetworkAccessManager, leaves allocations LeakSanitizer reports.
set_tests_properties(coverart PROPERTIES ENVIRONMENT LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan.supp)

# The tests of an item's own code link its widget library.
target_link_libraries(clock_test PRIVATE clockwidget)
target_link_libraries(clockfield_test PRIVATE clockwidget)
target_link_libraries(tasklayout_test PRIVATE taskswidget)
target_link_libraries(taskrow_test PRIVATE taskswidget)
target_link_libraries(tasks_test PRIVATE taskswidget)
target_link_libraries(tray_test PRIVATE traywidget)
target_link_libraries(worldlayout_test PRIVATE worldviewwidget)
target_link_libraries(worldview_test PRIVATE worldviewwidget)
target_link_libraries(panel_test PRIVATE render)
target_link_libraries(media_test PRIVATE mediawidget)
target_link_libraries(mediaformat_test PRIVATE mediawidget)
target_link_libraries(medialayout_test PRIVATE mediawidget)
target_link_libraries(soundlayout_test PRIVATE soundwidget)
# These load the built-ins from the build tree's plug-in directory.
add_dependencies(lineup_test builtins)
add_dependencies(panel_test builtins)
add_dependencies(shelves_test builtins)
add_dependencies(registry_test builtins)
add_dependencies(settingswindow_test builtins)

add_library(fakeplayer STATIC fakeplayer.cpp)
target_link_libraries(fakeplayer PUBLIC Qt6::DBus)
add_executable(fakeplayer_main fakeplayer_main.cpp)
set_target_properties(fakeplayer_main PROPERTIES OUTPUT_NAME fakeplayer)
target_link_libraries(fakeplayer_main PRIVATE fakeplayer Qt6::Gui)

add_executable(mpris_test mpris_test.cpp)
target_link_libraries(mpris_test PRIVATE muoncore fakeplayer Qt6::Test)
add_test(NAME mpris COMMAND mpris_test)
# The test starts its own bus; an address that leads nowhere catches anything that reaches for
# the session's.
set_tests_properties(mpris PROPERTIES ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/dev/null;DISPLAY=")

add_executable(statusitems_test statusitems_test.cpp)
target_link_libraries(statusitems_test PRIVATE traywidget Qt6::Test)
add_test(NAME statusitems COMMAND statusitems_test)
set_tests_properties(statusitems PROPERTIES ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/dev/null;QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=")

add_executable(layerdock_test layerdock_test.cpp)
target_link_libraries(layerdock_test PRIVATE muoncore Qt6::Test)
add_test(NAME layerdock COMMAND layerdock_test)
set_tests_properties(layerdock PROPERTIES SKIP_RETURN_CODE 77 ENVIRONMENT "QT_QPA_PLATFORMTHEME=;DISPLAY=")

# A plug-in for an interface this muon does not read, outside the plug-in directory so that the
# program never meets it.
qt_add_plugin(oldiid SHARED oldiid.cpp)
set_target_properties(oldiid PROPERTIES PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/muon/refused)
target_link_libraries(oldiid PRIVATE Qt6::Core)
add_dependencies(registry_test oldiid)
