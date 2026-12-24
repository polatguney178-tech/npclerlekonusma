
cmake_minimum_required(VERSION 3.18)

project(LivingCityAI LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Source files
set(LIVING_CITY_SOURCES
    src/LivingCityAI.cpp
)

# Verify source files
foreach(FILE ${LIVING_CITY_SOURCES})
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${FILE}")
        message(FATAL_ERROR "Missing source: ${FILE}")
    endif()
endforeach()

# Build Android shared library
add_library(LivingCityAI SHARED
    ${LIVING_CITY_SOURCES}
)

# Output name: libLivingCityAI.so
set_target_properties(LivingCityAI PROPERTIES
    OUTPUT_NAME "LivingCityAI"
    CXX_VISIBILITY_PRESET default
    VISIBILITY_INLINES_HIDDEN OFF
)

target_compile_features(LivingCityAI
    PUBLIC cxx_std_17
)

target_compile_options(LivingCityAI PRIVATE
    -Wall
    -Wextra
)

target_compile_definitions(LivingCityAI PRIVATE
    LIVING_CITY_AI_VERSION="0.2.0"
    LIVING_CITY_AI_ANDROID=1
)

message(STATUS "Living City AI Android build")
message(STATUS "ABI: ${ANDROID_ABI}")
message(STATUS "Platform: ${ANDROID_PLATFORM}")
message(STATUS "Library: libLivingCityAI.so")
