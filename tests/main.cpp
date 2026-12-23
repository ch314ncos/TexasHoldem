#include "GameTester.hpp"
#include <iostream>

int main() {
    GameTester tester;
    bool allPassed = tester.runAll();

    std::cout << "Passed: " << tester.getPassedTests() << '\n';
    std::cout << "Failed: " << tester.getFailedTests() << '\n';

    if (!allPassed) {
        std::cout << "\nFailures:\n";
        for (int i = 0; i < tester.getFailedTests(); ++i) 
            std::cout << "  - " << tester.getFailureMessage(i) << '\n';
        return 1;
    }

    return 0;
}