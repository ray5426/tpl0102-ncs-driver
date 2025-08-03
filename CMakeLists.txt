cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(tpl0102_project)

# Include the sample application
add_subdirectory(sample/basic)

# Include the driver source and headers
zephyr_include_directories(drivers/tpl0102-driver/include)
zephyr_library_sources(drivers/tpl0102-driver/src/tpl0102.c)

# Ensure Kconfig is processed
set(KCONFIG_ROOT ${CMAKE_SOURCE_DIR}/Kconfig)