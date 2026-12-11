cmake_minimum_required(VERSION 3.25)
project(RobRunESP VERSION 1.1.0.5 LANGUAGES CXX)

add_executable(RobRunESP
    src/main.cpp
    src/game_reader.cpp
    src/overlay.cpp
)

target_include_directories(RobRunESP PRIVATE include)
target_compile_features(RobRunESP PRIVATE cxx_std_20)
target_compile_definitions(RobRunESP PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0A00
)

if(MSVC)
    target_compile_options(RobRunESP PRIVATE /W4 /permissive- /EHsc)
    target_link_libraries(RobRunESP PRIVATE user32 gdi32)
endif()
