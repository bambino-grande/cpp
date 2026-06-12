add_library(labwork6_lib STATIC
    Utils.cpp
)

target_compile_features(labwork6_lib PUBLIC cxx_std_17)

target_include_directories(labwork6_lib PUBLIC ${CMAKE_SOURCE_DIR}/lib)

target_link_libraries(labwork6_lib PUBLIC cpr::cpr nlohmann_json::nlohmann_json)