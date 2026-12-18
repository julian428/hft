set(NAME TestTradingEngine)

add_executable(${NAME} TestTradingEngine.cpp TestTradingEngineManager.cpp)

target_link_libraries(${NAME} PRIVATE GTest::gtest_main TradingEngine)

include(GoogleTest)
gtest_discover_tests(${NAME})