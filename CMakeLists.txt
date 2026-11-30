cmake_minimum_required(VERSION 3.20)

project(sc_downloader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(sc-downloader
        src/main.cpp
        src/dependencies.cpp
        src/downloader.cpp
        src/config.cpp
)

if(MINGW)
    target_link_options(sc-downloader PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
    )
endif()

target_include_directories(sc-downloader PRIVATE include)

target_link_libraries(sc-downloader PRIVATE
        winhttp
        shell32
        ole32
)