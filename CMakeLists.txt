cmake_minimum_required(VERSION 3.16)

project(cpp_json_parser VERSION 0.1.0 LANGUAGES CXX)

add_library(json
    src/value.cpp
    src/serializer.cpp
    src/lexer.cpp
)

target_compile_features(json PUBLIC cxx_std_20)

target_include_directories(json
    PUBLIC include
    PRIVATE src
)

target_compile_options(json PRIVATE
    -Wall
    -Werror
    -Wextra
    -Wpedantic
    -Wshadow
    -Wnull-dereference
    -Wlogical-op
    -Wduplicated-cond
    -Wduplicated-branches
    -Wconversion
    -Wsign-conversion
    -Wswitch-enum
)

add_executable(json_example examples/main.cpp)

target_link_libraries(json_example PRIVATE json)

include(CTest)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
