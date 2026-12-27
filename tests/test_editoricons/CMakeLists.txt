set(TEST_NAME "testeditoricons")
add_executable(${TEST_NAME} testeditoricons.cpp)
target_link_libraries(${TEST_NAME} Qt5::Test ${PROJECT_NAME})
add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
