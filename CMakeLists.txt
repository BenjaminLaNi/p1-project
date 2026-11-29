cmake_minimum_required(VERSION 4.3)
project(p1_project C)

set(CMAKE_C_STANDARD 11)


list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/external/SDL3")
find_package(SDL3 REQUIRED)

add_executable(p1_project)

target_sources(p1_project
PRIVATE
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
)

target_include_directories(p1_project PRIVATE
        include
        external/Nuklear)

target_link_libraries(p1_project SDL3::SDL3)

add_custom_command(TARGET p1_project POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:SDL3::SDL3>"
        "$<TARGET_FILE_DIR:p1_project>"
        VERBATIM)
