cmake_minimum_required(VERSION 4.3)
project(p1_project C)
project(p1_testing C)

set(CMAKE_C_STANDARD 11)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

add_executable(p1_project
        src/main.c
        src/model.c
        src/random.c
        src/helper.c
        src/gui.c
        src/menu.c
        include/model.h
        include/random.h
        include/helper.h
        include/gui.h
        include/menu.h
        include/nuklear_config.h
        src/playback.c
        include/playback.h
        src/testing.c
)

add_executable(p1_testing
        src/model.c
        src/random.c
        src/helper.c
        src/gui.c
        src/menu.c
        include/model.h
        include/random.h
        include/helper.h
        include/gui.h
        include/menu.h
        include/nuklear_config.h
        src/playback.c
        include/playback.h
        src/testing.c
)

target_include_directories(p1_project PRIVATE
        include
        external/Nuklear
        external
)

target_include_directories(p1_testing PRIVATE
        include
        external/Nuklear
        external
)

target_link_libraries(p1_project PRIVATE SDL3::SDL3)
target_link_libraries(p1_testing PRIVATE SDL3::SDL3)
