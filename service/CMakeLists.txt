add_executable(nood_service src/main.cpp)
target_link_libraries(nood_service PRIVATE nood_core advapi32)
