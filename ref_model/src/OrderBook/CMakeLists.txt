set(NAME OrderBook)

add_library(${NAME}
    OrderBook.cpp 
    OrderBookManager.cpp
)

target_include_directories(${NAME} PUBLIC ${PROJECT_SOURCE_DIR}/include)