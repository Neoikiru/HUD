include(GoogleTest)

add_executable(hud_unit_tests
    test_app_config.cpp
    test_ar_camera.cpp
    test_atlas_allocator.cpp
    test_desktop_sim.cpp
    test_filters_and_pinch.cpp
    test_interaction_bridge.cpp
    test_panel_manager.cpp
    $<TARGET_OBJECTS:hud_panels>
)

target_link_libraries(hud_unit_tests PRIVATE
    hud_core
    hud_hw_desktop
    GTest::gtest_main
)

if(MSVC)
    target_compile_options(hud_unit_tests PRIVATE /W4)
else()
    target_compile_options(hud_unit_tests PRIVATE -Wall -Wextra -pedantic)
endif()

gtest_discover_tests(hud_unit_tests)
