cmake_minimum_required(VERSION 4.3)
project(p1_project C)

set(CMAKE_C_STANDARD 11)

include_directories(include)

add_executable(p1_project
        include/model.h
        include/random.h
        src/main.c
        src/model.c
        src/random.c
        include/helper.h
        src/helper.c)
