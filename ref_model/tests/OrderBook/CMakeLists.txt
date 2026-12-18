set(NAME TestOrderBook)

add_executable(${NAME} TestOrderBook.cpp TestOrderBookManager.cpp)

target_link_libraries(${NAME} PRIVATE GTest::gtest_main OrderBook)

include(GoogleTest)
gtest_discover_tests(${NAME})