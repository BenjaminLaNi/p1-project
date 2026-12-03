cmake_minimum_required(VERSION 4.3)
project(p1_project C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 11)

option(TRACY_ENABLE "Enable Tracy profiler" OFF)
option(TRACY_ON_DEMAND "Only record when the GUI is connected" ON)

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
        include/tracy.h
        include/tracy.h
)

target_include_directories(p1_project PRIVATE
        include
        external/Nuklear
        external
)

target_link_libraries(p1_project PRIVATE SDL3::SDL3)

if(TRACY_ENABLE)
    add_subdirectory(external/tracy EXCLUDE_FROM_ALL)
    target_link_libraries(p1_project PRIVATE Tracy::TracyClient)
    target_compile_definitions(p1_project PRIVATE TRACY_ENABLE)
endif()