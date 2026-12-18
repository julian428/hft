add_subdirectory(OrderBook)
add_subdirectory(TradingEngine)

set(NAME TestRefModelIntegration)

add_executable(${NAME} TestRefModelIntegration.cpp)
target_link_libraries(${NAME} PRIVATE GTest::gtest_main OrderBook TradingEngine)

include(GoogleTest)
gtest_discover_tests(${NAME})
