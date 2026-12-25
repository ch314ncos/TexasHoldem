#include "GameTester.hpp"
#include <iostream>


int main() {
    GameTester tester;
    bool allPassed = tester.runAll();

    return allPassed ? 0 : 1;
}