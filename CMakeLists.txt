cmake_minimum_required(VERSION 3.16)
project(chip8_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(chip8_test src/main.cpp src/chip8.cpp)
target_include_directories(chip8_test PRIVATE src)
target_link_libraries(chip8_test PRIVATE raylib)

if(EXISTS ${CMAKE_SOURCE_DIR}/src/roms)
    add_custom_command(TARGET chip8_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                ${CMAKE_SOURCE_DIR}/src/roms
                $<TARGET_FILE_DIR:chip8_test>/roms
    )
endif()