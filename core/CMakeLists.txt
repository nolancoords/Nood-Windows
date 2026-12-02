add_library(nood_core STATIC src/trusted_clock.cpp src/checkin.cpp)
target_include_directories(nood_core PUBLIC include)

add_executable(core_tests tests/clock_tests.cpp)
target_link_libraries(core_tests PRIVATE nood_core)
add_test(NAME core_tests COMMAND core_tests)
