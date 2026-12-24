
cmake_minimum_required(VERSION 3.18)

project(LivingCityAI LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(LivingCityAI STATIC
    src/LivingCityAI.cpp
)

target_include_directories(LivingCityAI
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(LivingCityAI PRIVATE
    -Wall
    -Wextra
    -fvisibility=hidden
)

target_compile_definitions(LivingCityAI
    PRIVATE
        LIVING_CITY_AI_VERSION="0.1.0"
)
