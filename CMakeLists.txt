cmake_minimum_required(VERSION 3.28)
project(LastPixel LANGUAGES CXX RC)   # RC = the Windows resource compiler (embeds the font, music and icon)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── One self-contained exe: SFML is linked statically, and so is the C / C++ runtime ──
# (nothing to install on the player's PC: no SFML DLLs, no OpenAL DLL, no Visual C++ redistributable)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_USE_STATIC_STD_LIBS ON CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# SFML is downloaded as a zip (no Git needed). Change the version if your code needs a newer SFML 3.
set(SFML_VERSION "3.0.0" CACHE STRING "SFML version to build against")
include(FetchContent)
FetchContent_Declare(SFML
    URL https://github.com/SFML/SFML/archive/refs/tags/${SFML_VERSION}.zip
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    SYSTEM)
FetchContent_MakeAvailable(SFML)

# every .cpp in this folder, except the old Win32 demo (main.cpp)
file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "/main\\.cpp$")

# the files the .rc embeds must exist, otherwise the exe would have no font or music
foreach(asset Nasa.ttf try.ogg LastPixel.ico)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${asset}")
        message(FATAL_ERROR "Missing ${asset}: put it next to CMakeLists.txt (it gets embedded in the exe).")
    endif()
endforeach()
set_source_files_properties(LastPixel.rc PROPERTIES OBJECT_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Nasa.ttf;${CMAKE_CURRENT_SOURCE_DIR}/try.ogg;${CMAKE_CURRENT_SOURCE_DIR}/LastPixel.ico")

add_executable(LastPixel WIN32 ${SOURCES} LastPixel.rc)
target_link_libraries(LastPixel PRIVATE SFML::Graphics SFML::Audio SFML::Window SFML::System)

if(MSVC)
    target_compile_options(LastPixel PRIVATE /utf-8 /W3)
    target_link_options(LastPixel PRIVATE /ENTRY:mainCRTStartup)   # a windowed exe (no console) that still starts at main()
endif()