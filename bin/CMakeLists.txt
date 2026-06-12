add_executable(${PROJECT_NAME} main.cpp)

target_link_libraries(${PROJECT_NAME} PRIVATE abelian_bmp_output)
# target_link_libraries(${PROJECT_NAME} PRIVATE )
target_include_directories(${PROJECT_NAME} PUBLIC ${PROJECT_SOURCE_DIR})