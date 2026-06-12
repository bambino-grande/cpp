set(SOURCES
    abelian.cpp
    bmpOut.cpp
)

set(HEADER
    abelian.h
    bmpOut.h
)

add_library(abelian_bmp_output ${SOURCES} ${HEADER})

# Поместить исполняемый файл в директорию bin
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin)