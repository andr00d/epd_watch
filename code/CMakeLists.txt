cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(watch)

FILE(GLOB app_sources include/*.h)
target_include_directories(app PRIVATE include)

zephyr_get(BUILD_TYPE SYSBUILD GLOBAL)
message(chosen board type="${BUILD_TYPE}")

if(BUILD_TYPE STREQUAL "watch")
target_sources(app PRIVATE 
        src/main.cpp
        src/display.cpp
        src/frame_buffer.cpp
        src/pages.cpp
        src/io.cpp
)

elseif(BUILD_TYPE STREQUAL "sim")
target_sources(app PRIVATE 
        src/main.cpp
        src/sim_display.cpp
        src/frame_buffer.cpp
        src/pages.cpp
        src/sim_io.cpp
)
endif()