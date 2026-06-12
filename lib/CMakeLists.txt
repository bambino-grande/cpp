set(SOURCES
    player.cpp
    game.cpp
)

set(HEADER
    player.h
    game.h
)

add_library(abelian_bmp_output ${SOURCES} ${HEADER})

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin)