add_library(itmoscript
    Lexer.cpp
    Parser.cpp
    AST.cpp
    Environment.cpp
    Value.cpp
    Interpreter.cpp
)

target_include_directories(itmoscript
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}    
        ${CMAKE_CURRENT_SOURCE_DIR}/../lib  
)

target_compile_features(itmoscript PUBLIC cxx_std_23)
