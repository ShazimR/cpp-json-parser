add_executable(test_value test_value.cpp)
target_link_libraries(test_value PRIVATE json)
add_test(NAME value COMMAND test_value)

add_executable(test_serializer test_serializer.cpp)
target_link_libraries(test_serializer PRIVATE json)
add_test(NAME serializer COMMAND test_serializer)
