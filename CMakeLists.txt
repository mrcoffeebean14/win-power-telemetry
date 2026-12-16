# Created by Mrcoffeebean14.
cmake_minimum_required(VERSION 3.10)
project(SysmonPerf VERSION 1.0 DESCRIPTION "Windows System Telemetry & Performance Monitor")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ensure MSVC or MinGW linking
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Source files for the main tool
set(SOURCES
    src/main.cpp
    src/TelemetryCollector.cpp
    src/AnomalyDetector.cpp
    src/Logger.cpp
)

# Main executable
add_executable(SysmonPerf ${SOURCES})

# Link against Windows PDH library
target_link_libraries(SysmonPerf pdh)

