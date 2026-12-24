#pragma once

#include "../src/GameEngine.hpp"

class GameTester {
    int passedTests_;
    int failedTests_;
    Array<Array<char, 256>, 256> failureMessages_;

    void testArray();
    void testGameConfig();
    void testPlayer();
    void testGameTable();
    void testBettingRound();
    void testPotManager();
    void testBotStrategies();
    void testGameEngine();

    // ... Misha's part ...
    void testCardsAndDeck();
    void testHandRank();
    void testHandEvaluator();
    void testSimpleStrategies();

    void check(bool condition, const char* message);

public:
    GameTester();
    ~GameTester() = default;

    GameTester(const GameTester&) = delete;
    GameTester& operator=(const GameTester&) = delete;

    bool runAll();
    int getPassedTests() const { return passedTests_; }
    int getFailedTests() const { return failedTests_; }
    const char* getFailureMessage(int index) const;
};