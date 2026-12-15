set(NAME TestTradingEngine)

add_executable(${NAME} TestTradingEngine.cpp)

target_link_libraries(${NAME} PRIVATE GTest::gtest_main TradingEngine)

incldue(include(GoogleTest))
gtest_discover_tests(${NAME})