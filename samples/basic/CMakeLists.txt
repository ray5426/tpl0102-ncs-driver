cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(tpl0102_sample)

target_sources(app PRIVATE src/main.c)
target_include_directories(app PRIVATE ${CMAKE_SOURCE_DIR}/../drivers/tpl0102/include)
zephyr_library_sources(${CMAKE_SOURCE_DIR}/../drivers/tpl0102/src/tpl0102.c)