cmake_minimum_required(VERSION 3.16)
project(ChessEngine VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Sources ──────────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/Board.cpp
    src/MoveGenerator.cpp
    src/Engine.cpp
    src/Game.cpp
    src/PieceRenderer.cpp
    src/MatchLogger.cpp
)

add_executable(ChessEngine ${SOURCES})

# ── SDL2 — always use our bundled deps/SDL2 (VC package layout) ──────────────
set(SDL2_ROOT     "${CMAKE_SOURCE_DIR}/deps/SDL2"     CACHE PATH "SDL2 root")
set(SDL2_TTF_ROOT "${CMAKE_SOURCE_DIR}/deps/SDL2_ttf" CACHE PATH "SDL2_ttf root")

target_include_directories(ChessEngine PRIVATE
    "${SDL2_ROOT}/include"        # flat: SDL.h, SDL_events.h, ...
    "${SDL2_TTF_ROOT}/include"    # flat: SDL_ttf.h
)

target_link_directories(ChessEngine PRIVATE
    "${SDL2_ROOT}/lib/x64"
    "${SDL2_TTF_ROOT}/lib/x64"
)

# SDL2main provides WinMain → main redirection for Windows GUI subsystem
target_link_libraries(ChessEngine PRIVATE SDL2main SDL2 SDL2_ttf)

# ── Windows: copy DLLs and assets to output dir ──────────────────────────────
if(WIN32)
    set(SDL2_DLL     "${SDL2_ROOT}/lib/x64/SDL2.dll")
    set(SDL2_TTF_DLL "${SDL2_TTF_ROOT}/lib/x64/SDL2_ttf.dll")

    add_custom_command(TARGET ChessEngine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL2_DLL}" $<TARGET_FILE_DIR:ChessEngine>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL2_TTF_DLL}" $<TARGET_FILE_DIR:ChessEngine>
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:ChessEngine>/assets"
        COMMENT "Copying DLLs and assets..."
    )
    # Also copy any freetype DLL that comes with SDL2_ttf VC package
    if(EXISTS "${SDL2_TTF_ROOT}/lib/x64/freetype.dll")
        add_custom_command(TARGET ChessEngine POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SDL2_TTF_ROOT}/lib/x64/freetype.dll"
                $<TARGET_FILE_DIR:ChessEngine>
            APPEND
        )
    endif()
endif()

# ── Optimisations ────────────────────────────────────────────────────────────
if(MSVC)
    target_compile_options(ChessEngine PRIVATE /O2 /W3)
else()
    target_compile_options(ChessEngine PRIVATE -O3 -Wall -Wextra)
    # Link threading support for std::thread
    find_package(Threads REQUIRED)
    target_link_libraries(ChessEngine PRIVATE Threads::Threads)
endif()
