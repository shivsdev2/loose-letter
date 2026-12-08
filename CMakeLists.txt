cmake_minimum_required(VERSION 3.16)

project(LooseLetters LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(WIN32)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
elseif(APPLE)
    set(CMAKE_MACOSX_RPATH ON)
endif()

include(FetchContent)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        5.5
)

FetchContent_Declare(
    box2d
    GIT_REPOSITORY https://github.com/erincatto/box2d.git
    GIT_TAG        v3.2.0
)

FetchContent_MakeAvailable(raylib box2d)

add_executable(LooseLetters
    src/main.cpp
    src/utils.cpp
    src/physics.cpp
    src/editor.cpp
    src/rendering.cpp
    src/font_manager.cpp
)

target_include_directories(LooseLetters PRIVATE src)

target_link_libraries(LooseLetters PRIVATE raylib box2d)

add_custom_command(
    TARGET LooseLetters POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/fonts/Roboto-Regular.ttf
        $<TARGET_FILE_DIR:LooseLetters>/Roboto-Regular.ttf
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/fonts
        $<TARGET_FILE_DIR:LooseLetters>/fonts
)

install(TARGETS LooseLetters DESTINATION bin)
install(FILES ${CMAKE_SOURCE_DIR}/fonts/Roboto-Regular.ttf DESTINATION bin)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/fonts/ DESTINATION bin/fonts)