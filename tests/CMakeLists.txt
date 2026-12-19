add_executable(test_value test_value.cpp)
target_link_libraries(test_value PRIVATE json)
add_test(NAME value COMMAND test_value)

add_executable(test_serializer test_serializer.cpp)
target_link_libraries(test_serializer PRIVATE json)
add_test(NAME serializer COMMAND test_serializer)

add_executable(test_lexer test_lexer.cpp)
target_link_libraries(test_lexer PRIVATE json)
target_include_directories(test_lexer PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_test(NAME lexer COMMAND test_lexer)
