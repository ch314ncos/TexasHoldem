cmake_minimum_required(VERSION 3.16)
project(TexasHoldem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(PokerCore
    src/Utils.cpp src/Utils.hpp
    src/Players.cpp src/Players.hpp
    src/GameEngine.cpp src/GameEngine.hpp
)
target_include_directories(PokerCore PUBLIC src)

qt_add_executable(TexasHoldem WIN32 src/main.cpp src/Gui.cpp src/Gui.hpp)
set_target_properties(TexasHoldem PROPERTIES AUTOMOC ON)
target_link_libraries(TexasHoldem PRIVATE PokerCore Qt6::Widgets)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/GameTester.cpp" AND
   EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/main.cpp")
    enable_testing()
    add_executable(PokerTests tests/main.cpp tests/GameTester.cpp)
    target_link_libraries(PokerTests PRIVATE PokerCore)
    add_test(NAME EngineTests COMMAND PokerTests)
endif()
