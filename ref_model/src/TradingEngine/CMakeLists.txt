set(NAME TradingEngine)

add_library(${NAME} 
    TradingEngine.cpp 
    TradingEngineManager.cpp
)

target_include_directories(${NAME} PUBLIC ${PROJECT_SOURCE_DIR}/include)