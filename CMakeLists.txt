cmake_minimum_required(VERSION 3.16)
project(TexasHoldem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Собираем ядро игры (все .cpp в src/, кроме main.cpp и Gui.cpp)
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER CORE_SOURCES EXCLUDE REGEX "main\\.cpp$|Gui\\.cpp$")

add_library(poker_core STATIC ${CORE_SOURCES})
target_include_directories(poker_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

# Основное приложение с графическим интерфейсом (Qt Widgets)
add_executable(TexasHoldem
    src/main.cpp
    src/Gui.cpp
    src/Gui.hpp
)
target_link_libraries(TexasHoldem PRIVATE poker_core Qt6::Widgets)

# Консольные тесты (без зависимости от Qt)
add_executable(TexasHoldemTests
    tests/main.cpp
    tests/GameTester.cpp
    tests/GameTester.hpp
)
target_link_libraries(TexasHoldemTests PRIVATE poker_core)

enable_testing()
add_test(NAME GameTester COMMAND TexasHoldemTests)