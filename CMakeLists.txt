cmake_minimum_required(VERSION 3.16)
project(SqlParserCombinator LANGUAGES CXX)

add_library(sql_parser_combinator
    sqlParserCombinator.cpp
    sqlGrammar.cpp
)
target_compile_features(sql_parser_combinator PUBLIC cxx_std_17)
target_include_directories(sql_parser_combinator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(ast_example examples/ast_example.cpp)
target_link_libraries(ast_example PRIVATE sql_parser_combinator)

include(CTest)
if(BUILD_TESTING)
    add_executable(sql_parser_tests tests.cpp)
    target_link_libraries(sql_parser_tests PRIVATE sql_parser_combinator)
    add_test(NAME sql_parser_tests COMMAND sql_parser_tests)
endif()
