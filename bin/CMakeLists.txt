add_executable(labwork6 main.cpp)

target_link_libraries(labwork6 PRIVATE labwork6_lib)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_SOURCE_DIR}/build/_deps/cpr-build/cpr/Debug/cpr.dll"
  $<TARGET_FILE_DIR:${PROJECT_NAME}>
)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_SOURCE_DIR}/build/_deps/curl-build/lib/Debug/libcurl-d.dll"
  $<TARGET_FILE_DIR:${PROJECT_NAME}>
)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_SOURCE_DIR}/build/_deps/zlib-build/Debug/zlib.dll"
  $<TARGET_FILE_DIR:${PROJECT_NAME}>
)