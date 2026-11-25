foreach(name asktosave font palette export extract library scheme paletteeditor palettepage sheet bevel layout order config itemstore dock clock client pages tasklayout thumbnails tray worldlayout worldview panel player pulse coverart mediaformat medialayout soundlayout registry)
    add_executable(${name}_test ${name}_test.cpp)
    target_link_libraries(${name}_test PRIVATE jiancore Qt6::Test)
    add_test(NAME ${name} COMMAND ${name}_test)
endforeach()
set_tests_properties(asktosave font palettepage sheet clock worldview panel registry PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# The tests of an item's own code link the item.
target_link_libraries(clock_test PRIVATE clock)
target_link_libraries(tasklayout_test PRIVATE tasks)
target_link_libraries(tray_test PRIVATE tray)
target_link_libraries(worldlayout_test PRIVATE worldview)
target_link_libraries(worldview_test PRIVATE worldview)
target_link_libraries(panel_test PRIVATE render)
target_link_libraries(mediaformat_test PRIVATE media)
target_link_libraries(medialayout_test PRIVATE media)
target_link_libraries(soundlayout_test PRIVATE sound)
target_link_libraries(registry_test PRIVATE builtins)

add_library(fakeplayer STATIC fakeplayer.cpp)
target_link_libraries(fakeplayer PUBLIC Qt6::DBus)
add_executable(fakeplayer_main fakeplayer_main.cpp)
set_target_properties(fakeplayer_main PROPERTIES OUTPUT_NAME fakeplayer)
target_link_libraries(fakeplayer_main PRIVATE fakeplayer Qt6::Gui)

add_executable(mpris_test mpris_test.cpp)
target_link_libraries(mpris_test PRIVATE jiancore fakeplayer Qt6::Test)
add_test(NAME mpris COMMAND mpris_test)
# The test starts its own bus; an address that leads nowhere catches anything that reaches for
# the session's.
set_tests_properties(mpris PROPERTIES ENVIRONMENT "DBUS_SESSION_BUS_ADDRESS=unix:path=/dev/null;DISPLAY=")
