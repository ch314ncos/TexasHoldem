# Texas Hold'em Poker

A C++ implementation of Texas Hold'em Poker with a Qt GUI, custom STL-free data structures and exception handling, and multiple bot strategies.

## Project Structure

```text
TexasHoldem/
|-- CMakeLists.txt
|-- README.md
|-- src/
|   |-- Utils.hpp / Utils.cpp           # Exception hierarchy, Array<T, N>, RandomGenerator
|   |-- Players.hpp / Players.cpp       # Player classes, actions, and bot strategies
|   |-- GameEngine.hpp / GameEngine.cpp # Game rules, betting rounds, pot management, table state
|   |-- Gui.hpp / Gui.cpp               # Qt UI widgets and presenter
|   |-- main.cpp                        # Application entry point
|-- tests/
    |-- GameTester.hpp / GameTester.cpp # Test suite
    |-- main.cpp                        # Test runner entry point
```