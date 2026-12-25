#pragma once

#include "../src/GameEngine.hpp"
#include <ctime>

class GameTester {
    int passed_;
    int failed_;

    void check(bool cond, const char* msg);
    void testArrayLoad();
    void testHandEvaluatorLoad();
    void testEngine1000Hands();

public:
    GameTester();
    bool runAll();
};