cmake_minimum_required(VERSION 3.20)
project(ScarlettPlus LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ScarlettPlus WIN32
    src/main.cpp
    src/booster.cpp
    src/monitor.cpp
    src/ui.cpp
    src/resource.rc
)

target_compile_definitions(ScarlettPlus PRIVATE
    UNICODE
    _UNICODE
    _WIN32_WINNT=0x0A00
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(ScarlettPlus PRIVATE
    user32
    gdi32
    gdiplus
    shell32
    advapi32
    psapi
    powrprof
    comdlg32
    ole32
    pdh
    dxgi
)

if(MSVC)
    target_compile_options(ScarlettPlus PRIVATE /W4 /O2 /EHsc /utf-8)
    # Disable linker-generated manifest because resource.rc already embeds app.manifest
    set_target_properties(ScarlettPlus PROPERTIES LINK_FLAGS "/MANIFEST:NO")
else()
    target_compile_options(ScarlettPlus PRIVATE -Wall -Wextra -O2)
    target_link_options(ScarlettPlus PRIVATE -municode -mwindows -static -static-libgcc -static-libstdc++)
endif()
