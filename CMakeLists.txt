cmake_minimum_required(VERSION 3.20)
project(new-folder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(new-folder SHARED
    src/DBE.cpp
    src/DBE.h
    src/Guids.h
    src/main.cpp
)

add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")

target_compile_definitions(new-folder PRIVATE UNICODE _UNICODE)

target_link_libraries(new-folder PRIVATE user32 shell32 ole32 oleaut32 gdi32)

set_target_properties(new-folder PROPERTIES PREFIX "")
